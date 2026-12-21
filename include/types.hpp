#pragma once

#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <type_traits>

constexpr std::size_t MAX_PLY = 128;
constexpr std::size_t MAX_MOVES = 218;
constexpr std::size_t MAX_GAME_PLY = 1024;

using Bitboard = std::uint64_t;

enum class Color : std::uint8_t { White = 0, Black = 1, Count = 2 };

enum class PieceType : std::uint8_t { None = 0, Pawn, Knight, Bishop, Rook, Queen, King, Count = 7 };

enum class Piece : std::uint8_t {
    None = 0,
    // clang-format off
    WhitePawn = 1, WhiteKnight, WhiteBishop, WhiteRook, WhiteQueen, WhiteKing,
    BlackPawn = 9, BlackKnight, BlackBishop, BlackRook, BlackQueen, BlackKing,
    // clang-format on
    Count = 16
};

enum Square : int {
    NoSquare = -1,
    // clang-format off
    A1, B1, C1, D1, E1, F1, G1, H1,
    A2, B2, C2, D2, E2, F2, G2, H2,
    A3, B3, C3, D3, E3, F3, G3, H3,
    A4, B4, C4, D4, E4, F4, G4, H4,
    A5, B5, C5, D5, E5, F5, G5, H5,
    A6, B6, C6, D6, E6, F6, G6, H6,
    A7, B7, C7, D7, E7, F7, G7, H7,
    A8, B8, C8, D8, E8, F8, G8, H8,
    // clang-format on
    SquareCount = 64
};

template <typename Enum>
    requires std::is_enum_v<Enum>
[[nodiscard]] constexpr std::size_t to_index(Enum value) noexcept {
    return static_cast<std::size_t>(value);
}

[[nodiscard]] constexpr int file_of(Square sq) noexcept {
    assert(sq >= 0 && sq < SquareCount);
    return to_index(sq) & 7; // x % 8
}

[[nodiscard]] constexpr int rank_of(Square sq) noexcept {
    assert(sq >= 0 && sq < SquareCount);
    return to_index(sq) >> 3; // x / 8
}

[[nodiscard]] constexpr Square make_square(int file, int rank) noexcept {
    assert(file >= 0 && file < 8 && rank >= 0 && rank < 8);
    return static_cast<Square>(rank * 8 + file);
}

[[nodiscard]] constexpr Bitboard square_bb(Square sq) noexcept {
    return (sq >= 0 && sq < SquareCount) ? (Bitboard{1} << sq) : Bitboard{0};
}

[[nodiscard]] constexpr int popcount(Bitboard bb) noexcept {
    return std::popcount(bb);
}

[[nodiscard]] constexpr Square lsb(Bitboard bb) noexcept {
    return bb ? static_cast<Square>(std::countr_zero(bb)) : static_cast<Square>(-1);
}

[[nodiscard]] constexpr Piece make_piece(Color c, PieceType pt) noexcept {
    if (c == Color::Count || pt == PieceType::None || pt == PieceType::Count) {
        return Piece::None;
    }
    return static_cast<Piece>((to_index(c) << 3) | to_index(pt));
}

[[nodiscard]] constexpr PieceType type_of(Piece pc) noexcept {
    if (pc == Piece::None || pc == Piece::Count) {
        return PieceType::None;
    }
    return static_cast<PieceType>(to_index(pc) & 7);
}

[[nodiscard]] constexpr Color color_of(Piece pc) noexcept {
    if (pc == Piece::None || pc == Piece::Count) {
        return Color::Count;
    }
    return static_cast<Color>(to_index(pc) >> 3);
}
