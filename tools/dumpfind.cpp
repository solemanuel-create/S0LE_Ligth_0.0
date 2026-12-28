// Procura um valor de 64 bits na memoria do dump e imprime contexto.
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>
#include <cstring>
#include <vector>
#include <string>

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

int wmain(int argc, wchar_t** argv) {
    // argv[1]=dump argv[2]=hex64 (little-endian value) [argv[3]=maxHits]
    unsigned long long needle = 0;
    if (argc > 2) needle = _wcstoui64(argv[2], nullptr, 16);
    ULONG maxHits = argc > 3 ? (ULONG)_wtoi(argv[3]) : 40;
    HANDLE f = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    HANDLE map = CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr);
    auto* base = (BYTE*)MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0);
    auto* hdr = (MINIDUMP_HEADER*)base;
    auto* dirs = (MINIDUMP_DIRECTORY*)(base + hdr->StreamDirectoryRva);
    DumpMem dm; dm.file = f; dm.mapping = base;
    std::vector<std::pair<ULONG64, ULONG64>> ranges; // start,end (virtual)
    for (ULONG i = 0; i < hdr->NumberOfStreams; ++i) {
        auto& d = dirs[i];
        if (d.StreamType == Memory64ListStream) {
            dm.mem64 = (MINIDUMP_MEMORY64_LIST*)(base + d.Location.Rva);
            ULONG64 acc = dm.mem64->BaseRva;
            for (ULONG j = 0; j < dm.mem64->NumberOfMemoryRanges; ++j) {
                auto& r = dm.mem64->MemoryRanges[j];
                ranges.push_back({r.StartOfMemoryRange, r.StartOfMemoryRange + r.DataSize});
                acc += r.DataSize;
            }
        } else if (d.StreamType == MemoryListStream) {
            dm.mem32 = (MINIDUMP_MEMORY_LIST*)(base + d.Location.Rva);
            for (ULONG j = 0; j < dm.mem32->NumberOfMemoryRanges; ++j) {
                auto& r = dm.mem32->MemoryRanges[j];
                ranges.push_back({r.StartOfMemoryRange, r.StartOfMemoryRange + r.Memory.DataSize});
            }
        }
    }
    printf("ranges=%zu needle=0x%llx\n", ranges.size(), needle);
    // varre ranges grandes (heap) em janelas
    std::vector<BYTE> buf(1 << 20);
    ULONG hits = 0;
    for (auto& rg : ranges) {
        ULONG64 size = rg.second - rg.first;
        if (size < 64 || size > (512ull << 20)) continue;
        for (ULONG64 off = 0; off < size && hits < maxHits; off += (buf.size() - 16 > 0 ? buf.size() - 16 : 1)) {
            ULONG want = (ULONG)(buf.size() < size - off ? buf.size() : size - off);
            if (!readMem(dm, rg.first + off, buf.data(), want)) break;
            for (ULONG k = 0; k + 8 <= want; k += 8) {
                unsigned long long v; memcpy(&v, buf.data() + k, 8);
                if (v == needle) {
                    ULONG64 addr = rg.first + off + k;
                    printf("HIT @0x%llx\n", (unsigned long long)addr);
                    // contexto: 64 bytes antes e 64 depois
                    BYTE ctx[160];
                    if (readMem(dm, addr - 64, ctx, sizeof(ctx))) {
                        for (int b = 0; b < 160; b += 16) {
                            printf("  %+05d ", b - 64);
                            for (int j = 0; j < 16; ++j) printf("%02x", ctx[b + j]);
                            printf("  ");
                            for (int j = 0; j < 16; ++j) {
                                unsigned char c = ctx[b + j];
                                printf("%c", c >= 32 && c < 127 ? c : '.');
                            }
                            printf("\n");
                        }
                    }
                    if (++hits >= maxHits) break;
                }
            }
        }
        if (hits >= maxHits) break;
    }
    printf("hits=%lu\n", hits);
    return 0;
}
