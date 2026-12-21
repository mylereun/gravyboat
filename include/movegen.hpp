#pragma once

#include "move.hpp"
#include "position.hpp"
#include "types.hpp"
#include <array>
#include <cassert>
#include <cstddef>

// 256 moves leaves headroom with the max amount of legal moves being 218
// because pseufo-legal lists can contain extra king moves into a check
// which increase it slightly
struct MoveList {
    std::array<Move, 256> moves{};
    std::size_t count = 0;

    constexpr void add(const Move& m) noexcept {
        assert(count < moves.size());
        moves[count++] = m;
    }

    [[nodiscard]] constexpr std::size_t size() const noexcept {
        return count;
    }

    [[nodiscard]] constexpr const Move* begin() const noexcept {
        return moves.data();
    }

    [[nodiscard]] constexpr const Move* end() const noexcept {
        return moves.data() + count;
    }
};

// every move the side to move can make if it can leave its own king in check
void generate_pseudo_legal(const Position& pos, MoveList& list);
// moves filtered by make / "is my king attacked?" / unmake
// position not const because it temp makes each move
void generate_legal(Position& pos, MoveList& list);
