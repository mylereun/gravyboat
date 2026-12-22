#pragma once

#include "types.hpp"
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <utility>

// h1, g1... -> b1, a1 its flipped as MSB is on the left. LERF
inline constexpr Bitboard FileA = 0x0101010101010101ULL; // 0 0 0 0 0 0 0 1
inline constexpr Bitboard FileH = 0x8080808080808080ULL; // 1 0 0 0 0 0 0 0
inline constexpr Bitboard NotFileA = ~FileA;
inline constexpr Bitboard NotFileH = ~FileH;
inline constexpr Bitboard NotFileAB = ~(FileA | (FileA << 1)); // 1 1 1 1 1 1 0 0
inline constexpr Bitboard NotFileGH = ~(FileH | (FileH >> 1)); // 0 0 1 1 1 1 1 1

inline constexpr Bitboard ray_attacks(Square sq, Bitboard occ, int df, int dr) noexcept {
    if !consteval {
        assert((df != 0) || (dr != 0));
        assert(to_index(sq) < 64);
    }

    Bitboard attacks{0};
    int file = file_of(sq);
    int rank = rank_of(sq);

    while (true) {
        file += df;
        rank += dr;

        if (file < 0 || file >= 8 || rank < 0 || rank >= 8) {
            break;
        }

        const Square target = make_square(file, rank);
        const Bitboard target_bb = square_bb(target);
        attacks |= target_bb;

        if ((occ & target_bb) != 0) {
            break;
        }
    }

    return attacks;
}

// +9 +7 for white & -9 -7 for black
inline constexpr Bitboard pawn_attacks_from(Color c, Square sq) noexcept {
    if !consteval {
        assert(c == Color::White || c == Color::Black);
        assert(to_index(sq) < 64);
    }

    const Bitboard sqbb = square_bb(sq);

    switch (c) {
    case Color::White:
        return ((sqbb & NotFileH) << 9) | ((sqbb & NotFileA) << 7);
    case Color::Black:
        return ((sqbb & NotFileA) >> 9) | ((sqbb & NotFileH) >> 7);
    default:
        std::unreachable();
    }
}

// +17 +15 +10 +6 and the negatives
inline constexpr Bitboard knight_attacks_from(Square sq) noexcept {
    if !consteval {
        assert(to_index(sq) < 64);
    }

    const Bitboard sqbb = square_bb(sq);

    return ((sqbb & NotFileH) << 17) | ((sqbb & NotFileA) << 15) | ((sqbb & NotFileGH) << 10) |
           ((sqbb & NotFileAB) << 6) | ((sqbb & NotFileGH) >> 6) | ((sqbb & NotFileAB) >> 10) |
           ((sqbb & NotFileH) >> 15) | ((sqbb & NotFileA) >> 17);
}

// +9 +8 +7 +1 and negatives
inline constexpr Bitboard king_attacks_from(Square sq) noexcept {
    if !consteval {
        assert(to_index(sq) < 64);
    }

    const Bitboard sqbb = square_bb(sq);

    return ((sqbb & NotFileH) << 9) | (sqbb << 8) | ((sqbb & NotFileA) << 7) | ((sqbb & NotFileH) << 1) |
           ((sqbb & NotFileA) >> 9) | (sqbb >> 8) | ((sqbb & NotFileH) >> 7) | ((sqbb & NotFileA) >> 1);
}

inline constexpr std::array<std::array<Bitboard, 64>, 2> make_pawn_attacks() noexcept {
    std::array<std::array<Bitboard, 64>, 2> table{};

    for (std::size_t sq = 0; sq < 64; ++sq) {
        table[to_index(Color::White)][sq] = pawn_attacks_from(Color::White, static_cast<Square>(sq));
        table[to_index(Color::Black)][sq] = pawn_attacks_from(Color::Black, static_cast<Square>(sq));
    }

    return table;
}

inline constexpr std::array<Bitboard, 64> make_knight_attacks() noexcept {
    std::array<Bitboard, 64> table{};

    for (std::size_t sq = 0; sq < 64; ++sq) {
        table[sq] = knight_attacks_from(static_cast<Square>(sq));
    }

    return table;
}

inline constexpr std::array<Bitboard, 64> make_king_attacks() noexcept {
    std::array<Bitboard, 64> table{};

    for (std::size_t sq = 0; sq < 64; ++sq) {
        table[sq] = king_attacks_from(static_cast<Square>(sq));
    }

    return table;
}

inline constexpr Bitboard rook_attacks_slow(Square sq, Bitboard occ) noexcept {
    return ray_attacks(sq, occ, 1, 0) | ray_attacks(sq, occ, -1, 0) | ray_attacks(sq, occ, 0, 1) |
           ray_attacks(sq, occ, 0, -1);
}

inline constexpr Bitboard bishop_attacks_slow(Square sq, Bitboard occ) noexcept {
    return ray_attacks(sq, occ, 1, 1) | ray_attacks(sq, occ, -1, 1) | ray_attacks(sq, occ, 1, -1) |
           ray_attacks(sq, occ, -1, -1);
}

inline constexpr Bitboard queen_attacks_slow(Square sq, Bitboard occ) noexcept {
    return rook_attacks_slow(sq, occ) | bishop_attacks_slow(sq, occ);
}

namespace attacks::detail {

inline constexpr Bitboard Rank1 = Bitboard{0xFF};
inline constexpr Bitboard Rank8 = Rank1 << 56;

struct Magic {
    Bitboard mask{};  // relevant occupancy squares (edges not counted)
    Bitboard magic{}; // multipler that hashes (occ & mask) without collisions
    std::uint32_t offset{};
    std::uint32_t shift{}; // 64 - popcount(mask)
};

// precomputed by a sparse random search. Hard coded so program startup only has to fill the tables
// init() still checks every entry so a wrong magic fails an assert over quitely allowing a wrong attack
// clang-format off
inline constexpr std::array<Bitboard, 64> RookMagics = {{
    Bitboard{0x008000908064c000ULL}, Bitboard{0x0040200040001000ULL}, Bitboard{0x0180100080a0010aULL}, Bitboard{0x8880041000800800ULL},
    Bitboard{0x1200100201200804ULL}, Bitboard{0x0200020004011008ULL}, Bitboard{0x2180010000800600ULL}, Bitboard{0x0200005088210204ULL},
    Bitboard{0x0400800040008021ULL}, Bitboard{0x0400400020005000ULL}, Bitboard{0x8240801000200080ULL}, Bitboard{0x8611001004200900ULL},
    Bitboard{0x008180800c001800ULL}, Bitboard{0x0100800200800400ULL}, Bitboard{0x0a02000102000408ULL}, Bitboard{0x8020802300104280ULL},
    Bitboard{0x0080004000402000ULL}, Bitboard{0xe010104000402000ULL}, Bitboard{0x0800808010002000ULL}, Bitboard{0xa280210008100100ULL},
    Bitboard{0x0001818014000800ULL}, Bitboard{0xa002010100080400ULL}, Bitboard{0x0080240001020870ULL}, Bitboard{0x0001020004048845ULL},
    Bitboard{0x0081826280004004ULL}, Bitboard{0x2020810900284000ULL}, Bitboard{0x0200100080802000ULL}, Bitboard{0x0200080080100080ULL},
    Bitboard{0x8083080100100500ULL}, Bitboard{0x4406000901000400ULL}, Bitboard{0x0005020080800100ULL}, Bitboard{0x0090204200008114ULL},
    Bitboard{0x0010400094800420ULL}, Bitboard{0x0900804000802002ULL}, Bitboard{0x0201001841002000ULL}, Bitboard{0x4100080080801000ULL},
    Bitboard{0x4540040080800800ULL}, Bitboard{0x0002001004040020ULL}, Bitboard{0x0281195814001002ULL}, Bitboard{0x1240800040800100ULL},
    Bitboard{0x0880042000524004ULL}, Bitboard{0x02c080410206002cULL}, Bitboard{0x0801200241050010ULL}, Bitboard{0x8400080010008080ULL},
    Bitboard{0x0008000500090010ULL}, Bitboard{0x0082009084020008ULL}, Bitboard{0x4012000108020004ULL}, Bitboard{0x9000104d08860004ULL},
    Bitboard{0x2004204114800100ULL}, Bitboard{0x0148802112400300ULL}, Bitboard{0x0202842000100880ULL}, Bitboard{0x001b080080900080ULL},
    Bitboard{0x001a002008100600ULL}, Bitboard{0x0004008004020080ULL}, Bitboard{0x5181000600040300ULL}, Bitboard{0x0000044401128a00ULL},
    Bitboard{0x8044110480002441ULL}, Bitboard{0x2008110084402202ULL}, Bitboard{0x90806005090010c1ULL}, Bitboard{0x000420310a004a42ULL},
    Bitboard{0x0023001004020801ULL}, Bitboard{0x0882001008040102ULL}, Bitboard{0x000230088118020cULL}, Bitboard{0x0000019025040042ULL},
}};

inline constexpr std::array<Bitboard, 64> BishopMagics = {{
    Bitboard{0x0020428400408200ULL}, Bitboard{0x2008010104210004ULL}, Bitboard{0x02d0009200480190ULL}, Bitboard{0x0018158b00010100ULL},
    Bitboard{0x02c4042132048008ULL}, Bitboard{0x020082202000c221ULL}, Bitboard{0x4000421050080009ULL}, Bitboard{0x0210140202022020ULL},
    Bitboard{0x00c0101410042248ULL}, Bitboard{0x0405204800d48080ULL}, Bitboard{0x3800c89200420002ULL}, Bitboard{0x180844124a020440ULL},
    Bitboard{0x04403410a8002221ULL}, Bitboard{0x4040209004200400ULL}, Bitboard{0x084004020202a204ULL}, Bitboard{0x3010002104022000ULL},
    Bitboard{0x00200240a9110900ULL}, Bitboard{0x2302800404080210ULL}, Bitboard{0x0204188800240010ULL}, Bitboard{0x8048000c01401200ULL},
    Bitboard{0x120c001a11040900ULL}, Bitboard{0x0000401200500440ULL}, Bitboard{0x00004040840420a0ULL}, Bitboard{0x0020930822880804ULL},
    Bitboard{0x4044401090900161ULL}, Bitboard{0x0034100015210804ULL}, Bitboard{0x8004100009010120ULL}, Bitboard{0x48c8080000820500ULL},
    Bitboard{0x0080848004002000ULL}, Bitboard{0x0801004012005044ULL}, Bitboard{0x000080902c040400ULL}, Bitboard{0x0004009005004100ULL},
    Bitboard{0x0b103010048a0200ULL}, Bitboard{0x8004100203181a00ULL}, Bitboard{0x0800140200100080ULL}, Bitboard{0x8401010800910040ULL},
    Bitboard{0x0840010011290040ULL}, Bitboard{0x40100214202e1000ULL}, Bitboard{0x0842040040010840ULL}, Bitboard{0x0028010040010860ULL},
    Bitboard{0x00080202a2051000ULL}, Bitboard{0x4200841008084204ULL}, Bitboard{0x0021120110000d02ULL}, Bitboard{0x48c1004208000084ULL},
    Bitboard{0x0010088100414400ULL}, Bitboard{0x0021101000420580ULL}, Bitboard{0x0010040558401410ULL}, Bitboard{0x200c0c82a1050205ULL},
    Bitboard{0x0011108820088000ULL}, Bitboard{0x0001011910120402ULL}, Bitboard{0x1580008608091248ULL}, Bitboard{0x8010018020880c02ULL},
    Bitboard{0x20a1101032088480ULL}, Bitboard{0x0080100408082800ULL}, Bitboard{0x28100401140401c0ULL}, Bitboard{0x8002102200930012ULL},
    Bitboard{0x4001040082080200ULL}, Bitboard{0x082200a498081808ULL}, Bitboard{0x000508610080d003ULL}, Bitboard{0x0052020044842402ULL},
    Bitboard{0x4800a00140c84840ULL}, Bitboard{0x5000000848080820ULL}, Bitboard{0x0101086004240040ULL}, Bitboard{0x0028280808005014ULL},
}};
// clang-format on

struct SliderTables {
    static constexpr std::size_t RookSize = 102400;
    static constexpr std::size_t BishopSize = 5248;

    std::array<Magic, 64> rook_magic{};
    std::array<Magic, 64> bishop_magic{};
    std::array<Bitboard, RookSize> rook_table{};
    std::array<Bitboard, BishopSize> bishop_table{};

    SliderTables() {
        init(rook_magic, rook_table, RookMagics, true);
        init(bishop_magic, bishop_table, BishopMagics, false);
    }

  private:
    template <std::size_t N>
    static void init(std::array<Magic, 64>& magics, std::array<Bitboard, N>& table,
        const std::array<Bitboard, 64>& numbers, bool rook) {
        std::array<Bitboard, 4096> occs{};
        std::array<Bitboard, 4096> refs{};
        std::uint32_t offset{};

        for (int i = 0; i < 64; ++i) {
            const Square sq = static_cast<Square>(i);

            // a rays last square never changes teh attack set
            // so edges are not a part of the mask
            // except the edges the piece itsself is on though
            const Bitboard edges = ((Rank1 | Rank8) & ~(Bitboard{0xFF} << (8 * rank_of(sq)))) |
                                   ((FileA | FileH) & ~(FileA << file_of(sq)));

            const Bitboard mask = (rook ? rook_attacks_slow(sq, 0) : bishop_attacks_slow(sq, 0)) & ~edges;
            const int bits = popcount(mask);
            const std::size_t size = std::size_t{1} << bits;

            Magic& m = magics[static_cast<std::size_t>(i)];
            m.mask = mask;
            m.magic = numbers[static_cast<std::size_t>(i)];
            m.shift = static_cast<std::uint32_t>(64 - bits);
            m.offset = offset;
            Bitboard* slice = table.data() + offset;

            // carry rippler enumeration of every subset of the mask
            std::size_t n{};
            Bitboard occ{};
            do {
                occs[n] = occ;
                refs[n] = rook ? rook_attacks_slow(sq, occ) : bishop_attacks_slow(sq, occ);
                ++n;
                occ = (occ - mask) & mask;
            } while (occ != 0);

            // attacks sets are never empty so a 0 marks an unused slot
            for (std::size_t k = 0; k < n; ++k) {
                const std::size_t idx = static_cast<std::size_t>((occs[k] * m.magic) >> m.shift);
                assert(slice[idx] == 0 || slice[idx] == refs[k]); // bad magic
                slice[idx] = refs[k];
            }

            offset += static_cast<std::uint32_t>(size);
        }

        assert(offset == N);
    }
};

inline const SliderTables sliders{};

} // namespace attacks::detail

namespace attacks {

inline constexpr auto pawn = make_pawn_attacks();
inline constexpr auto knight = make_knight_attacks();
inline constexpr auto king = make_king_attacks();

[[nodiscard]] inline Bitboard rook(Square sq, Bitboard occ) noexcept {
    const detail::Magic& m = detail::sliders.rook_magic[to_index(sq)];
    return detail::sliders
        .rook_table[m.offset + static_cast<std::size_t>(((occ & m.mask) * m.magic) >> m.shift)];
}

[[nodiscard]] inline Bitboard bishop(Square sq, Bitboard occ) noexcept {
    const detail::Magic& m = detail::sliders.bishop_magic[to_index(sq)];
    return detail::sliders
        .bishop_table[m.offset + static_cast<std::size_t>(((occ & m.mask) * m.magic) >> m.shift)];
}

[[nodiscard]] inline Bitboard queen(Square sq, Bitboard occ) noexcept {
    return rook(sq, occ) | bishop(sq, occ);
}
} // namespace attacks
