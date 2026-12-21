#include "movegen.hpp"
#include "attacks.hpp"
#include "move.hpp"
#include "position.hpp"
#include "types.hpp"
#include <array>
#include <cassert>
#include <cstdint>

namespace {

inline Square pop_lsb(Bitboard& bb) noexcept {
    const Square s = lsb(bb);
    bb &= bb - 1;
    return s;
}

constexpr Color opposite(Color c) noexcept {
    return c == Color::White ? Color::Black : Color::White;
}

void add_targets(MoveList& list, Square from, Bitboard targets) {
    while (targets) {
        const Square to = pop_lsb(targets);
        list.add(Move{.from = from, .to = to});
    }
}

void add_promotions(MoveList& list, Square from, Square to) {
    for (const PieceType pt : {PieceType::Queen, PieceType::Rook, PieceType::Bishop, PieceType::Knight}) {
        list.add(Move{.from = from, .to = to, .type = MoveType::Promotion, .promotion = pt});
    }
}

void gen_pawn_moves(const Position& pos, MoveList& list, Color us, Bitboard enemy, Bitboard occ) {
    const int up = (us == Color::White) ? 8 : -8;
    const int start_rank = (us == Color::White) ? 1 : 6;
    const int promo_rank = (us == Color::White) ? 7 : 0;
    const Square ep = pos.st->epSquare;

    Bitboard pawns = pos.pieces[to_index(PieceType::Pawn)] & pos.colors[to_index(us)];
    while (pawns) {
        const Square from = pop_lsb(pawns);

        // pushes
        const int one_i = static_cast<int>(from) + up;
        if (one_i >= 0 && one_i < 64) {
            const Square one = static_cast<Square>(one_i);
            if ((occ & square_bb(one)) == 0) {
                if (rank_of(one) == promo_rank) {
                    add_promotions(list, from, one);
                } else {
                    list.add(Move{.from = from, .to = one});
                    if (rank_of(from) == start_rank) {
                        const Square two = static_cast<Square>(one_i + up);
                        if ((occ & square_bb(two)) == 0) {
                            list.add(Move{.from = from, .to = two, .type = MoveType::DoublePush});
                        }
                    }
                }
            }
        }

        // captures + capture promoos
        const Bitboard pawn_attacks = attacks::pawn[to_index(us)][to_index(from)];
        Bitboard caps = pawn_attacks & enemy;
        while (caps) {
            const Square to = pop_lsb(caps);
            if (rank_of(to) == promo_rank) {
                add_promotions(list, from, to);
            } else {
                list.add(Move{.from = from, .to = to});
            }
        }

        // en passant
        // no enemy mask needed because the ep square is empty
        if (ep != NoSquare && (pawn_attacks & square_bb(ep)) != 0) {
            list.add(Move{.from = from, .to = ep, .type = MoveType::EnPassant});
        }
    }
}

void gen_castling(const Position& pos, MoveList& list, Color us, Bitboard occ) {
    const Color them = opposite(us);
    const std::uint8_t rights = pos.st->castlingRights;
    const int base = (us == Color::White) ? 0 : 2; // K=1 Q=2 k=4 q=8
    const bool king_side = (rights & (1 << base)) != 0;
    const bool queen_side = (rights & (2 << base)) != 0;
    if (!king_side && !queen_side) {
        return;
    }

    const int rank = (us == Color::White) ? 0 : 7;
    const Square ksq = make_square(4, rank);
    const Piece king = make_piece(us, PieceType::King);
    const Piece rook = make_piece(us, PieceType::Rook);

    if (pos.mailbox[to_index(ksq)] != king || pos.is_square_attacked(ksq, them)) {
        return;
    }

    if (king_side) {
        const Square f = make_square(5, rank);
        const Square g = make_square(6, rank);
        const Square rook_sq = make_square(7, rank);
        if (pos.mailbox[to_index(rook_sq)] == rook && (occ & (square_bb(f) | square_bb(g))) == 0 &&
            !pos.is_square_attacked(f, them) && !pos.is_square_attacked(g, them)) {
            list.add(Move{.from = ksq, .to = g, .type = MoveType::Castling});
        }
    }

    if (queen_side) {
        const Square d = make_square(3, rank);
        const Square c = make_square(2, rank);
        const Square b = make_square(1, rank);
        const Square rook_sq = make_square(0, rank);
        // b file only needs to be empty as the king never crosses it
        if (pos.mailbox[to_index(rook_sq)] == rook &&
            (occ & (square_bb(b) | square_bb(c) | square_bb(d))) == 0 && !pos.is_square_attacked(d, them) &&
            !pos.is_square_attacked(c, them)) {
            list.add(Move{.from = ksq, .to = c, .type = MoveType::Castling});
        }
    }
}

} // namespace

void generate_pseudo_legal(const Position& pos, MoveList& list) {
    const Color us = pos.sideToMove;
    const Color them = opposite(us);
    const Bitboard own = pos.colors[to_index(us)];
    const Bitboard enemy = pos.colors[to_index(them)];
    const Bitboard occ = own | enemy;
    const Bitboard not_own = ~own;

    Bitboard bb = pos.pieces[to_index(PieceType::Knight)] & own;
    while (bb) {
        const Square from = pop_lsb(bb);
        add_targets(list, from, attacks::knight[to_index(from)] & not_own);
    }

    bb = pos.pieces[to_index(PieceType::Bishop)] & own;
    while (bb) {
        const Square from = pop_lsb(bb);
        add_targets(list, from, attacks::bishop(from, occ) & not_own);
    }

    bb = pos.pieces[to_index(PieceType::Rook)] & own;
    while (bb) {
        const Square from = pop_lsb(bb);
        add_targets(list, from, attacks::rook(from, occ) & not_own);
    }

    bb = pos.pieces[to_index(PieceType::Queen)] & own;
    while (bb) {
        const Square from = pop_lsb(bb);
        add_targets(list, from, attacks::queen(from, occ) & not_own);
    }

    bb = pos.pieces[to_index(PieceType::King)] & own;
    while (bb) {
        const Square from = pop_lsb(bb);
        add_targets(list, from, attacks::king[to_index(from)] & not_own);
    }

    gen_pawn_moves(pos, list, us, enemy, occ);
    gen_castling(pos, list, us, occ);
}

void generate_legal(Position& pos, MoveList& list) {
    MoveList pseudo;
    generate_pseudo_legal(pos, pseudo);

    const Color us = pos.sideToMove;
    const Color them = opposite(us);

    for (const Move& m : pseudo) {
        pos.make_move(m);
        const Bitboard kings = pos.pieces[to_index(PieceType::King)] & pos.colors[to_index(us)];
        if (kings != 0 && !pos.is_square_attacked(lsb(kings), them)) {
            list.add(m);
        }
        pos.unmake_move(m);
    }
}
