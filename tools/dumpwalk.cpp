// Analisa dump minidump do sole_app: excecao + stack walk por varredura de return addresses.
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

#pragma comment(lib, "dbghelp.lib")

struct DumpMem {
    HANDLE file = INVALID_HANDLE_VALUE;
    PVOID mapping = nullptr;
    MINIDUMP_MEMORY64_LIST* mem64 = nullptr;
    MINIDUMP_MEMORY_LIST* mem32 = nullptr;
};

static bool readMem(DumpMem& d, ULONG64 addr, void* out, ULONG size) {
    if (d.mem64) {
        ULONG64 rva = 0, acc = d.mem64->BaseRva;
        for (ULONG i = 0; i < d.mem64->NumberOfMemoryRanges; ++i) {
            auto& r = d.mem64->MemoryRanges[i];
            if (addr >= r.StartOfMemoryRange && addr + size <= r.StartOfMemoryRange + r.DataSize) {
                rva = acc + (addr - r.StartOfMemoryRange);
                break;
            }
            acc += r.DataSize;
        }
        if (!rva) return false;
        LARGE_INTEGER off; off.QuadPart = (LONGLONG)rva;
        SetFilePointerEx(d.file, off, nullptr, FILE_BEGIN);
        DWORD got = 0;
        return ReadFile(d.file, out, size, &got, nullptr) && got == size;
    }
    if (d.mem32) {
        for (ULONG i = 0; i < d.mem32->NumberOfMemoryRanges; ++i) {
            auto& r = d.mem32->MemoryRanges[i];
            if (addr >= r.StartOfMemoryRange && addr + size <= r.StartOfMemoryRange + r.Memory.DataSize) {
                memcpy(out, (const BYTE*)d.mapping + r.Memory.Rva + (addr - r.StartOfMemoryRange), size);
                return true;
            }
        }
    }
    return false;
}

struct ModRange { ULONG64 base, size; };

int wmain(int argc, wchar_t** argv) {
    if (argc < 2) { wprintf(L"uso: dumpwalk <dump.dmp>\n"); return 1; }
    const wchar_t* dump = argv[1];

    HANDLE f = CreateFileW(dump, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) { printf("open dump falhou %lu\n", GetLastError()); return 1; }
    HANDLE map = CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr);
    PVOID base = MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0);

    auto* hdr = (MINIDUMP_HEADER*)base;
    if (hdr->Signature != 'PMDM' && hdr->Signature != 'MDMP') { printf("nao e dump\n"); return 1; }
    auto* dirs = (MINIDUMP_DIRECTORY*)((BYTE*)base + hdr->StreamDirectoryRva);
    MINIDUMP_EXCEPTION_STREAM* exc = nullptr;
    MINIDUMP_MODULE_LIST* mods = nullptr;
    MINIDUMP_THREAD_LIST* threads = nullptr;
    DumpMem dm;
    dm.file = f; dm.mapping = base;
    for (ULONG i = 0; i < hdr->NumberOfStreams; ++i) {
        auto& d = dirs[i];
        switch (d.StreamType) {
        case ExceptionStream: exc = (MINIDUMP_EXCEPTION_STREAM*)((BYTE*)base + d.Location.Rva); break;
        case ModuleListStream: mods = (MINIDUMP_MODULE_LIST*)((BYTE*)base + d.Location.Rva); break;
        case ThreadListStream: threads = (MINIDUMP_THREAD_LIST*)((BYTE*)base + d.Location.Rva); break;
        case Memory64ListStream: dm.mem64 = (MINIDUMP_MEMORY64_LIST*)((BYTE*)base + d.Location.Rva); break;
        case MemoryListStream: dm.mem32 = (MINIDUMP_MEMORY_LIST*)((BYTE*)base + d.Location.Rva); break;
        }
    }
    printf("streams=%lu mods=%u threads=%u exc=%s\n", hdr->NumberOfStreams,
           mods ? mods->NumberOfModules : 0, threads ? threads->NumberOfThreads : 0,
           exc ? "sim" : "nao");

    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
    HANDLE proc = GetCurrentProcess();
    SymInitializeW(proc, nullptr, FALSE);
    SymSetSearchPathW(proc, L"SRV*C:\\symbols*https://msdl.microsoft.com/download/symbols");

    std::vector<ModRange> exeRanges;
    if (mods) {
        for (ULONG i = 0; i < mods->NumberOfModules; ++i) {
            auto& m = mods->Modules[i];
            auto* ms = (MINIDUMP_STRING*)((BYTE*)base + m.ModuleNameRva);
            wchar_t name[MAX_PATH];
            wcsncpy(name, ms->Buffer, (ms->Length / 2 < MAX_PATH - 1 ? ms->Length / 2 : MAX_PATH - 1));
            SymLoadModuleExW(proc, nullptr, name, nullptr, m.BaseOfImage, m.SizeOfImage, nullptr, 0);
            if (wcsstr(name, L"sole_app.exe")) exeRanges.push_back({m.BaseOfImage, m.SizeOfImage});
        }
    }

    auto symAt = [&](ULONG64 addr, char* out, size_t outsz) {
        char sb[sizeof(SYMBOL_INFO) + 512];
        auto* s = (SYMBOL_INFO*)sb;
        s->SizeOfStruct = sizeof(SYMBOL_INFO); s->MaxNameLen = 500;
        DWORD64 d = 0;
        if (SymFromAddr(proc, addr, &d, s)) {
            snprintf(out, outsz, "%s + 0x%llx", s->Name, (unsigned long long)d);
            return true;
        }
        snprintf(out, outsz, "?");
        return false;
    };

    if (exc) {
        auto& e = exc->ExceptionRecord;
        printf("EXCEPTION code=0x%08lx addr=0x%llx nparams=%lu\n",
               e.ExceptionCode, (unsigned long long)e.ExceptionAddress, e.NumberParameters);
        for (ULONG i = 0; i < e.NumberParameters && i < 4; ++i)
            printf("  param[%lu]=0x%llx\n", i, (unsigned long long)e.ExceptionInformation[i]);
        char sym[600];
        symAt(e.ExceptionAddress, sym, sizeof(sym));
        printf("FAULT: %s\n", sym);
        IMAGEHLP_LINE64 line; line.SizeOfStruct = sizeof(line);
        DWORD ldisp = 0;
        if (SymGetLineFromAddr64(proc, e.ExceptionAddress, &ldisp, &line))
            printf("LINE: %S:%lu +%lu\n", line.FileName, line.LineNumber, ldisp);
    }

    if (exc && threads) {
        DWORD excTid = exc->ThreadId;
        for (ULONG i = 0; i < threads->NumberOfThreads; ++i) {
            auto& t = threads->Threads[i];
            if (t.ThreadId != excTid) continue;
            auto* ctx = (CONTEXT*)((BYTE*)base + t.ThreadContext.Rva);
            printf("EXC-THREAD %lu RIP=0x%llx RSP=0x%llx\n", t.ThreadId,
                   (unsigned long long)ctx->Rip, (unsigned long long)ctx->Rsp);
            char sym[600]; symAt(ctx->Rip, sym, sizeof(sym));
            printf("  RIP: %s\n", sym);
            // varre a stack atras de return addresses dentro do sole_app.exe
            ULONG64 sp = ctx->Rsp;
            ULONG64 end = t.Stack.StartOfMemoryRange + t.Stack.Memory.DataSize;
            if (end <= sp || end - sp > 0x200000) end = sp + 0x200000;
            std::vector<BYTE> buf(0x8000);
            int shown = 0;
            ULONG64 lastSymAddr = 0;
            while (sp < end && shown < 60) {
                ULONG64 want = (buf.size() < end - sp ? buf.size() : end - sp);
                // alinha para 8
                want &= ~7ULL;
                if (want < 16) break;
                if (!readMem(dm, sp, buf.data(), (ULONG)want)) break;
                for (ULONG64 off = 0; off + 8 <= want; off += 8) {
                    ULONG64 v; memcpy(&v, buf.data() + off, 8);
                    bool inExe = false;
                    for (auto& r : exeRanges)
                        if (v >= r.base && v < r.base + r.size) { inExe = true; break; }
                    if (!inExe || v == lastSymAddr) continue;
                    lastSymAddr = v;
                    char s2[600];
                    if (symAt(v, s2, sizeof(s2)) && s2[0] != '?') {
                        printf("  stack+0x%04llx -> %s\n",
                               (unsigned long long)(sp + off - ctx->Rsp), s2);
                        if (++shown >= 60) break;
                    }
                }
                sp += want;
            }
        }
    }
    SymCleanup(proc);
    return 0;
}
