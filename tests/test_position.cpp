#include "../include/position.hpp"
#include <cassert>
#include <cstdio>

void check_boards(const Position& pos) {
    for (int i = 0; i < SquareCount; ++i) {
        const Square sq = static_cast<Square>(i);
        const Piece pc = pos.mailbox[to_index(sq)];

        for (int c = 0; c < static_cast<int>(Color::Count); ++c) {
            const bool set = (pos.colors[c] & square_bb(sq)) != 0;
            assert(set == (color_of(pc) == static_cast<Color>(c)));
        }

        for (int pt = static_cast<int>(PieceType::Pawn); pt < static_cast<int>(PieceType::Count); ++pt) {
            const bool set = (pos.pieces[pt] & square_bb(sq)) != 0;
            assert(set == (type_of(pc) == static_cast<PieceType>(pt)));
        }
    }
}

int main() {
    Position pos;

    // starting pos
    pos.set_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    check_boards(pos);
    assert(popcount(pos.colors[0] | pos.colors[1]) == 32);
    assert(pos.mailbox[E1] == Piece::WhiteKing);
    assert(pos.mailbox[D8] == Piece::BlackQueen);
    assert(pos.mailbox[E4] == Piece::None);
    assert(pos.sideToMove == Color::White);
    assert(pos.st->castlingRights == 15);
    assert(pos.st->epSquare == NoSquare);
    assert(pos.st->halfMoveClock == 0);
    assert(pos.st->capturedPiece == Piece::None);

    // reuse pos to check that old pieces and state get replaced
    pos.set_fen("r3k2r/8/8/8/8/8/8/R3K2R b Kq - 12 34");
    check_boards(pos);
    assert(popcount(pos.colors[0] | pos.colors[1]) == 6);
    assert(pos.mailbox[D8] == Piece::None);
    assert(pos.sideToMove == Color::Black);
    assert(pos.st->castlingRights == 9); // K = 1, q = 8
    assert(pos.st->halfMoveClock == 12);

    // en passant
    pos.set_fen("4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1");
    check_boards(pos);
    assert(pos.mailbox[E4] == Piece::WhitePawn);
    assert(pos.st->epSquare == E3);
    assert(pos.st->castlingRights == 0);

    std::puts("all position tests passed");
}
