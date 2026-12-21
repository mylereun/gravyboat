#pragma once

#include "movegen.hpp"
#include "position.hpp"
#include "types.hpp"
#include <cstdint>
#include <cstdio>
#include <string>

inline std::string move_to_string(const Move& m) {
    std::string s;
    s += static_cast<char>('a' + file_of(m.from));
    s += static_cast<char>('1' + rank_of(m.from));
    s += static_cast<char>('a' + file_of(m.to));
    s += static_cast<char>('1' + rank_of(m.to));
    if (m.type == MoveType::Promotion) {
        switch (m.promotion) {
        case PieceType::Knight:
            s += 'n';
            break;
        case PieceType::Bishop:
            s += 'b';
            break;
        case PieceType::Rook:
            s += 'r';
            break;
        default:
            s += 'q';
            break;
        }
    }
    return s;
}

inline std::uint64_t perft(Position& pos, int depth) {
    if (depth == 0) {
        return 1;
    }

    MoveList list;
    generate_legal(pos, list);
    if (depth == 1) {
        return list.size();
    }

    std::uint64_t nodes = 0;
    for (const Move& m : list) {
        pos.make_move(m);
        nodes += perft(pos, depth - 1);
        pos.unmake_move(m);
    }
    return nodes;
}

inline std::uint64_t perft_divide(Position& pos, int depth) {
    MoveList list;
    generate_legal(pos, list);

    std::uint64_t total = 0;
    for (const Move& m : list) {
        pos.make_move(m);
        const std::uint64_t n = (depth <= 1) ? 1 : perft(pos, depth - 1);
        pos.unmake_move(m);
        std::printf("%s: %llu\n", move_to_string(m).c_str(), static_cast<unsigned long long>(n));
        total += n;
    }
    std::printf("\nNodes searched: %llu\n", static_cast<unsigned long long>(total));
    return total;
}
