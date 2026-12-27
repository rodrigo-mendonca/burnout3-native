// eu_program.h -- the European disc's game program (SLES-52584, SLES_525.84: English, Spanish, Dutch, Swedish) as the US
// one the port runs.
//
// The port's code is native, generated from the US program, and reads the program file only for its data, at the US
// addresses. The European program holds the same data at other addresses, with a few strings and tables more. to_us()
// builds from it a file with the US program's layout: each piece of data moved to its US address and the addresses in it
// turned into US ones (eu_program_map.h: a map of addresses; every byte comes from the player's disc). The code is left
// out, zeros in its place: the port never runs or reads it.
//
// discfs.h serves the result as SLUS_210.50 on a disc that has SLES_525.84 and no SLUS_210.50, so the launcher, the game
// and the renderer read the European disc as they read the US one.
//
// What the program is, is told by its size and the values of its 4844 address words, not by a hash of the whole file: a
// fan translation changes text in it and nothing else. The other European disc's program (SLES-52585) is not this one.
#ifndef B3ASSET_EU_PROGRAM_H
#define B3ASSET_EU_PROGRAM_H

#include "b3asset/eu_program_map.h"
#include "b3port/game_program.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace b3asset::eu_program {

inline constexpr const char* kName = "SLES_525.84";
inline constexpr std::size_t kEuSize = 4075224;
// both programs: one PT_LOAD, its header at 0x34, from file offset 0x100 to address 0x100000
inline constexpr std::uint32_t kProgramHeader = 0x34, kFileOffset = 0x100, kBase = 0x100000;
inline constexpr std::uint32_t kEuFileBytes = 0x3E2C00;                       // the European segment's size in the file
inline constexpr std::uint32_t kUsFileBytes = 0x3E2680;                       // the US one's
inline constexpr std::uint32_t kBssDelta = kEuFileBytes - kUsFileBytes;       // the .bss follows the data in both

inline std::uint32_t word(const std::uint8_t* p) {
    return std::uint32_t(p[0]) | std::uint32_t(p[1]) << 8 | std::uint32_t(p[2]) << 16 | std::uint32_t(p[3]) << 24;
}
inline void put_word(std::uint8_t* p, std::uint32_t v) {
    for (int k = 0; k < 4; ++k) p[k] = std::uint8_t(v >> (8 * k));
}

// FNV-1a 64 of the address words of a file in the US layout
inline std::uint64_t pointers_hash(const std::vector<std::uint8_t>& us) {
    std::uint64_t h = 0xcbf29ce484222325ull;
    for (const Pointers& r : kPointers)
        for (std::uint32_t k = 0; k < r.count; ++k) {
            const std::uint8_t* p = us.data() + kFileOffset + (r.at + k * r.stride - kBase);
            for (int b = 0; b < 4; ++b) h = (h ^ p[b]) * 0x100000001b3ull;
        }
    return h;
}

inline bool one_segment(const std::vector<std::uint8_t>& d, std::uint32_t file_bytes) {
    if (d.size() < std::size_t(kFileOffset) + file_bytes || std::memcmp(d.data(), "\x7f" "ELF", 4) != 0 || word(&d[0x1C]) != kProgramHeader) return false;
    const std::uint8_t* ph = &d[kProgramHeader];
    return word(ph) == 1 && word(ph + 4) == kFileOffset && word(ph + 8) == kBase && word(ph + 16) == file_bytes && word(ph + 20) >= file_bytes + kBssDelta;
}

// `eu` (SLES_525.84) in the US layout. False: not that program (`us` is then empty).
inline bool to_us(const std::vector<std::uint8_t>& eu, std::vector<std::uint8_t>& us) {
    us.clear();
    if (eu.size() != kEuSize || !one_segment(eu, kEuFileBytes)) return false;
    std::vector<std::uint8_t> out(std::size_t(b3port::kRetailProgramSize), 0);
    std::memcpy(out.data(), eu.data(), kFileOffset);
    put_word(&out[kProgramHeader + 16], kUsFileBytes);
    put_word(&out[kProgramHeader + 20], word(&eu[kProgramHeader + 20]) - kBssDelta);
    for (const Segment& s : kSegments)
        std::memcpy(&out[kFileOffset + (s.begin - kBase)], &eu[kFileOffset + (s.begin + s.delta - kBase)], s.end - s.begin);
    if (pointers_hash(out) != kPointersEu) return false;
    for (const Pointers& r : kPointers)
        for (std::uint32_t k = 0; k < r.count; ++k) {
            std::uint8_t* p = &out[kFileOffset + (r.at + k * r.stride - kBase)];
            put_word(p, word(p) - std::uint32_t(r.delta));
        }
    // the game's two text files: the names at the US ones' place are the European discs' last language's (discfs.h
    // serves the US names on this disc)
    std::memcpy(&out[kFileOffset + (kGlobalName - kBase)], "Data/GlobalUS.bin", sizeof "Data/GlobalUS.bin");
    std::memcpy(&out[kFileOffset + (kHeadName - kBase)], "Data/HeadUS.bin", sizeof "Data/HeadUS.bin");
    us = std::move(out);
    return true;
}

// `d` is what to_us() makes
inline bool converted(const std::vector<std::uint8_t>& d) {
    return d.size() == b3port::kRetailProgramSize && one_segment(d, kUsFileBytes) && pointers_hash(d) == kPointersUs;
}

inline constexpr b3port::KnownProgram kConverted = {b3port::kRetailProgramSize, 0, "the European program (SLES-52584) in the US layout", false};

// The program `d` (its FNV-1a 64 `fnv`) when the port runs it: a known US one, or the converted European one
inline const b3port::KnownProgram* accepted(const std::vector<std::uint8_t>& d, std::uint64_t fnv) {
    if (const b3port::KnownProgram* k = b3port::known_program(d.size(), fnv)) return k;
    return converted(d) ? &kConverted : nullptr;
}

}  // namespace b3asset::eu_program

#endif
