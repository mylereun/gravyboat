#pragma once

#include "move.hpp"
#include "types.hpp"
#include <array>
#include <string_view>

struct StateInfo {
    Bitboard zobristKey{};
    Bitboard checkers{};
    std::array<Bitboard, to_index(Color::Count)> pinned{};
    Piece capturedPiece = Piece::None;
    uint8_t castlingRights{};
    Square epSquare = NoSquare;
    uint8_t halfMoveClock{};

    friend bool operator==(const StateInfo&, const StateInfo&) = default;
};

struct Position {
    // brings back the default ctor as declaring the copy ctor removes
    Position() = default;

    // no copy or move because a copys st would point into the original history
    Position(const Position&) = delete;
    Position& operator=(const Position&) = delete;

    std::array<Bitboard, to_index(PieceType::Count)> pieces{};
    std::array<Bitboard, to_index(Color::Count)> colors{};
    std::array<Piece, to_index(SquareCount)> mailbox{};
    Color sideToMove = Color::White;
    int ply{};

    std::array<StateInfo, MAX_PLY> history{};
    StateInfo* st = nullptr;

    void set_fen(std::string_view fen);
    void make_move(Move m);
    void unmake_move(Move m);
    bool in_check() const {
        return st->checkers != 0;
    }
    void put_piece(Piece pc, Square sq) noexcept;
    void remove_piece(Square sq) noexcept;
    void move_piece(Square from, Square to) noexcept;
    void update_checkers() noexcept;

    [[nodiscard]] Bitboard attackers_to(Square sq, Bitboard occ) const noexcept;
    [[nodiscard]] bool is_square_attacked(Square sq, Color by) const noexcept;
};

inline constexpr bool is_lowercase_ascii(char c) noexcept {
    return c >= 'a' && c <= 'z';
}

inline constexpr bool is_uppercase_ascii(char c) noexcept {
    return c >= 'A' && c <= 'Z';
}

inline constexpr char to_lower_ascii(char c) noexcept {
    return is_uppercase_ascii(c) ? static_cast<char>(c - 'A' + 'a') : c;
}
