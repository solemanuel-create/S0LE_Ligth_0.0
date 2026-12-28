// Stack walk da thread da excecao resolvendo TODOS os modulos.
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
                rva = acc + (addr - r.StartOfMemoryRange); break;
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
struct Mod { ULONG64 base, size; std::wstring name; };

int wmain(int argc, wchar_t** argv) {
    HANDLE f = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    HANDLE map = CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr);
    auto base = (BYTE*)MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0);
    auto* hdr = (MINIDUMP_HEADER*)base;
    auto* dirs = (MINIDUMP_DIRECTORY*)(base + hdr->StreamDirectoryRva);
    MINIDUMP_EXCEPTION_STREAM* exc = nullptr;
    MINIDUMP_MODULE_LIST* mods = nullptr;
    MINIDUMP_THREAD_LIST* threads = nullptr;
    DumpMem dm; dm.file = f; dm.mapping = base;
    for (ULONG i = 0; i < hdr->NumberOfStreams; ++i) {
        auto& d = dirs[i];
        switch (d.StreamType) {
        case ExceptionStream: exc = (MINIDUMP_EXCEPTION_STREAM*)(base + d.Location.Rva); break;
        case ModuleListStream: mods = (MINIDUMP_MODULE_LIST*)(base + d.Location.Rva); break;
        case ThreadListStream: threads = (MINIDUMP_THREAD_LIST*)(base + d.Location.Rva); break;
        case Memory64ListStream: dm.mem64 = (MINIDUMP_MEMORY64_LIST*)(base + d.Location.Rva); break;
        case MemoryListStream: dm.mem32 = (MINIDUMP_MEMORY_LIST*)(base + d.Location.Rva); break;
        }
    }
    SymSetOptions(SYMOPT_UNDNAME | SYMOPT_DEFERRED_LOADS | SYMOPT_LOAD_LINES);
    HANDLE proc = GetCurrentProcess();
    SymInitializeW(proc, nullptr, FALSE);
    SymSetSearchPathW(proc, L"C:\\Users\\FELIPE\\Documents\\GitHub\\S0LE_Ligth_0.0\\build\\par-validation-20261227\\Release;SRV*C:\\symbols*https://msdl.microsoft.com/download/symbols");
    std::vector<Mod> ranges;
    if (mods) for (ULONG i = 0; i < mods->NumberOfModules; ++i) {
        auto& m = mods->Modules[i];
        auto* ms = (MINIDUMP_STRING*)(base + m.ModuleNameRva);
        wchar_t name[MAX_PATH];
        wcsncpy(name, ms->Buffer, (ms->Length / 2 < MAX_PATH - 1 ? ms->Length / 2 : MAX_PATH - 1));
        SymLoadModuleExW(proc, nullptr, name, nullptr, m.BaseOfImage, m.SizeOfImage, nullptr, 0);
        // nome curto do modulo
        const wchar_t* slash = wcsrchr(name, L'\\');
        ranges.push_back({m.BaseOfImage, m.SizeOfImage, slash ? slash + 1 : name});
        if (wcsstr(name, L"sole_app") || wcsstr(name, L"Qt6Widgets") || wcsstr(name, L"Qt6Core"))
            printf("MOD %ls base=0x%llx size=0x%llx\n", (slash ? slash + 1 : name),
                   (unsigned long long)m.BaseOfImage, (unsigned long long)m.SizeOfImage);
    }
    auto modOf = [&](ULONG64 v) -> const Mod* {
        for (auto& m : ranges) if (v >= m.base && v < m.base + m.size) return &m;
        return nullptr;
    };
    auto symAt = [&](ULONG64 addr, char* out, size_t n) {
        char sb[sizeof(SYMBOL_INFO) + 400]; auto* s = (SYMBOL_INFO*)sb;
        s->SizeOfStruct = sizeof(SYMBOL_INFO); s->MaxNameLen = 400;
        DWORD64 d = 0;
        if (SymFromAddr(proc, addr, &d, s)) { snprintf(out, n, "%s+0x%llx", s->Name, (unsigned long long)d); return; }
        snprintf(out, n, "?");
    };
    DWORD excTid = exc ? exc->ThreadId : 0;
    printf("excTid=%lu\n", excTid);
    for (ULONG i = 0; i < threads->NumberOfThreads; ++i) {
        auto& t = threads->Threads[i];
        if (excTid && t.ThreadId != excTid) {
            // resume so outras threads: so RIP + simbolo
            auto* c2 = (CONTEXT*)(base + t.ThreadContext.Rva);
            char s9[500]; symAt(c2->Rip, s9, sizeof(s9));
            printf("THREAD %lu RIP=0x%llx %s\n", t.ThreadId,
                   (unsigned long long)c2->Rip, s9);
            continue;
        }
        auto* ctx = (CONTEXT*)(base + t.ThreadContext.Rva);
        printf("THREAD %lu RIP=0x%llx RSP=0x%llx\n", t.ThreadId,
               (unsigned long long)ctx->Rip, (unsigned long long)ctx->Rsp);
        { char s3[500]; symAt(ctx->Rip, s3, sizeof(s3));
          printf("  RIP-SYM %s\n", s3);
          printf("  REGS rax=%llx rbx=%llx rcx=%llx rdx=%llx rsi=%llx rdi=%llx rbp=%llx r8=%llx r9=%llx r10=%llx r11=%llx r12=%llx r13=%llx r14=%llx r15=%llx\n",
                 (unsigned long long)ctx->Rax, (unsigned long long)ctx->Rbx,
                 (unsigned long long)ctx->Rcx, (unsigned long long)ctx->Rdx,
                 (unsigned long long)ctx->Rsi, (unsigned long long)ctx->Rdi,
                 (unsigned long long)ctx->Rbp, (unsigned long long)ctx->R8,
                 (unsigned long long)ctx->R9, (unsigned long long)ctx->R10,
                 (unsigned long long)ctx->R11, (unsigned long long)ctx->R12,
                 (unsigned long long)ctx->R13, (unsigned long long)ctx->R14,
                 (unsigned long long)ctx->R15);
          BYTE code[32];
          if (readMem(dm, ctx->Rip, code, sizeof(code))) {
              printf("  CODE ");
              for (int b = 0; b < 32; ++b) printf("%02x", code[b]);
              printf("\n");
          }
          fflush(stdout);
          DWORD ldisp = 0; IMAGEHLP_LINE64 line; memset(&line, 0, sizeof(line));
          line.SizeOfStruct = sizeof(line);
          if (SymGetLineFromAddr64(proc, ctx->Rip, &ldisp, &line))
              printf("  RIP-LINE %s:%lu (+%lu)\n", line.FileName, (unsigned long)line.LineNumber, (unsigned long)ldisp);
          fflush(stdout);
        }
        ULONG64 sp = ctx->Rsp;
        ULONG64 end = t.Stack.StartOfMemoryRange + t.Stack.Memory.DataSize;
        if (end - sp > 0x40000) end = sp + 0x40000;
        std::vector<BYTE> buf(0x8000);
        int shown = 0;
        ULONG64 prev = 0;
        while (sp < end && shown < 50) {
            ULONG64 want = (buf.size() < end - sp ? buf.size() : end - sp) & ~7ULL;
            if (want < 16 || !readMem(dm, sp, buf.data(), (ULONG)want)) break;
            for (ULONG64 off = 0; off + 8 <= want; off += 8) {
                ULONG64 v; memcpy(&v, buf.data() + off, 8);
                auto* m = modOf(v);
                if (!m || v == prev) continue;
                prev = v;
                char s2[500]; symAt(v, s2, sizeof(s2));
                printf("  +0x%05llx [%ls] %s\n", (unsigned long long)(sp + off - ctx->Rsp), m->name.c_str(), s2);
                if (m->name.find(L"sole_app") != std::wstring::npos) {
                    DWORD ld = 0; IMAGEHLP_LINE64 ln; memset(&ln, 0, sizeof(ln));
                    ln.SizeOfStruct = sizeof(ln);
                    if (SymGetLineFromAddr64(proc, v, &ld, &ln))
                        printf("      -> %s:%lu (+%lu)\n", ln.FileName, (unsigned long)ln.LineNumber, (unsigned long)ld);
                    fflush(stdout);
                }
                if (++shown >= 50) break;
            }
            sp += want;
        }
    }
    SymCleanup(proc);
    return 0;
}
