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

// +9 +7 for white & -9 -7 for black
inline constexpr Bitboard pawn_attacks_from(Color c, Square sq) noexcept {
    if !consteval {
        assert(c == Color::White || c == Color::Black);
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
    const Bitboard sqbb = square_bb(sq);

    return ((sqbb & NotFileH) << 17) | ((sqbb & NotFileA) << 15) | ((sqbb & NotFileGH) << 10) |
           ((sqbb & NotFileAB) << 6) | ((sqbb & NotFileGH) >> 6) | ((sqbb & NotFileAB) >> 10) |
           ((sqbb & NotFileH) >> 15) | ((sqbb & NotFileA) >> 17);
}

// +9 +8 +7 +1 and negatives
inline constexpr Bitboard king_attacks_from(Square sq) noexcept {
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

namespace attacks {

inline constexpr auto pawn = make_pawn_attacks();
inline constexpr auto knight = make_knight_attacks();
inline constexpr auto king = make_king_attacks();

} // namespace attacks
