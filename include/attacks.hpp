#pragma once

#include "types.hpp"
#include <array>
#include <cassert>
#include <cstddef>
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

namespace attacks {

inline constexpr auto pawn = make_pawn_attacks();
inline constexpr auto knight = make_knight_attacks();
inline constexpr auto king = make_king_attacks();

inline constexpr Bitboard rook(Square sq, Bitboard occ) noexcept {
    return rook_attacks_slow(sq, occ);
}

inline constexpr Bitboard bishop(Square sq, Bitboard occ) noexcept {
    return bishop_attacks_slow(sq, occ);
}

inline constexpr Bitboard queen(Square sq, Bitboard occ) noexcept {
    return queen_attacks_slow(sq, occ);
}

} // namespace attacks
