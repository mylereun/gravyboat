#include "../include/position.hpp"
#include <cassert>
#include <cstdio>
#include <initializer_list>

namespace {

constexpr Bitboard squares_bb(std::initializer_list<Square> sqs) noexcept {
    Bitboard bb = 0ULL;
    for (Square sq : sqs) {
        bb |= square_bb(sq);
    }
    return bb;
}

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

void test_starting_position_attacks() {
    Position pos;
    pos.set_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    check_boards(pos);

    assert(pos.is_square_attacked(Square::E3, Color::White));
    assert(pos.is_square_attacked(Square::F3, Color::White));
    assert(pos.is_square_attacked(Square::E6, Color::Black));
    assert(!pos.is_square_attacked(Square::E4, Color::White));
    assert(!pos.is_square_attacked(Square::E5, Color::Black));

    const Bitboard occ = pos.colors[to_index(Color::White)] | pos.colors[to_index(Color::Black)];
    assert(pos.attackers_to(Square::D1, occ) == squares_bb({Square::E1}));
    assert(pos.attackers_to(Square::E8, occ) == squares_bb({Square::D8}));
}

void test_pawn_polarity_and_knights() {
    Position pos;
    pos.set_fen("4k3/8/3p4/6N1/4P3/8/8/4K3 w - - 0 1");
    check_boards(pos);

    const Bitboard occ = pos.colors[to_index(Color::White)] | pos.colors[to_index(Color::Black)];
    assert(pos.attackers_to(Square::D5, occ) == squares_bb({Square::E4}));
    assert(pos.attackers_to(Square::F5, occ) == squares_bb({Square::E4}));
    assert(pos.attackers_to(Square::E5, occ) == squares_bb({Square::D6}));
    assert(pos.attackers_to(Square::C5, occ) == squares_bb({Square::D6}));

    assert(pos.is_square_attacked(Square::E6, Color::White));
    assert(pos.is_square_attacked(Square::F7, Color::White));
    assert(pos.is_square_attacked(Square::E4, Color::White));
    assert(!pos.is_square_attacked(Square::E4, Color::Black));
}

void test_sliding_blockers_and_xray_occ() {
    Position pos;
    pos.set_fen("4k3/8/7q/8/p7/5p2/8/R1B1K3 w - - 0 1");
    check_boards(pos);

    const Bitboard board_occ = pos.colors[to_index(Color::White)] | pos.colors[to_index(Color::Black)];

    assert(!pos.is_square_attacked(Square::A5, Color::White));
    assert(pos.attackers_to(Square::A4, board_occ) == squares_bb({Square::A1}));

    assert(!pos.is_square_attacked(Square::G4, Color::White));

    const Bitboard occ_without_blocker = board_occ & ~square_bb(Square::A4);
    assert((pos.attackers_to(Square::A5, occ_without_blocker) & square_bb(Square::A1)) != 0ULL);

    pos.set_fen("4k3/8/8/8/8/4Q3/8/4R2K b - - 0 1");
    check_boards(pos);
    const Bitboard occ2 = pos.colors[to_index(Color::White)] | pos.colors[to_index(Color::Black)];
    assert(pos.attackers_to(Square::E3, occ2) == squares_bb({Square::E1}));
}

void test_king_attacks() {
    Position pos;
    pos.set_fen("8/8/8/4k3/8/4K3/8/8 w - - 0 1");
    check_boards(pos);

    const Bitboard occ = pos.colors[to_index(Color::White)] | pos.colors[to_index(Color::Black)];
    assert(pos.is_square_attacked(Square::D5, Color::Black));
    assert(pos.is_square_attacked(Square::E4, Color::Black));
    assert(pos.attackers_to(Square::D4, occ) == squares_bb({Square::E5, Square::E3}));
}

} // namespace

int main() {
    Position pos;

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

    pos.set_fen("r3k2r/8/8/8/8/8/8/R3K2R b Kq - 12 34");
    check_boards(pos);
    assert(popcount(pos.colors[0] | pos.colors[1]) == 6);
    assert(pos.mailbox[D8] == Piece::None);
    assert(pos.sideToMove == Color::Black);
    assert(pos.st->castlingRights == 9); // K = 1, q = 8
    assert(pos.st->halfMoveClock == 12);

    pos.set_fen("4k3/8/8/8/4P3/8/8/4K3 b - e3 0 1");
    check_boards(pos);
    assert(pos.mailbox[E4] == Piece::WhitePawn);
    assert(pos.st->epSquare == E3);
    assert(pos.st->castlingRights == 0);

    test_starting_position_attacks();
    test_pawn_polarity_and_knights();
    test_sliding_blockers_and_xray_occ();
    test_king_attacks();

    std::puts("all position tests passed");
}
