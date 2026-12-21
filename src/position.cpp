#include "position.hpp"
#include "attacks.hpp"
#include "types.hpp"
#include <array>
#include <cassert>
#include <cstdint>
#include <exception>
#include <sstream>
#include <string>
#include <string_view>

namespace {

constexpr PieceType char_to_piece_type(char c) noexcept {
    switch (to_lower_ascii(c)) {
    case 'p':
        return PieceType::Pawn;
    case 'n':
        return PieceType::Knight;
    case 'b':
        return PieceType::Bishop;
    case 'r':
        return PieceType::Rook;
    case 'q':
        return PieceType::Queen;
    case 'k':
        return PieceType::King;
    default:
        return PieceType::None;
    }
}

constexpr Square parse_square(std::string_view token) noexcept {
    if (token.size() != 2) {
        return NoSquare;
    }

    const int file = token[0] - 'a';
    const int rank = token[1] - '1';

    if (file < 0 || file >= 8 || rank < 0 || rank >= 8) {
        return NoSquare;
    }

    return make_square(file, rank);
}

// castling rights that survive a move touching each square (K=1 Q=2 k=4 q=8)
constexpr std::array<std::uint8_t, 64> castling_mask = [] {
    std::array<std::uint8_t, 64> m{};
    m.fill(15);
    m[A1] = 13;
    m[E1] = 12;
    m[H1] = 14;
    m[A8] = 7;
    m[E8] = 3;
    m[H8] = 11;
    return m;
}();

} // namespace

void Position::set_fen(std::string_view fen) {
    pieces.fill(0);
    colors.fill(0);
    mailbox.fill(Piece::None);

    ply = 0;
    st = &history[ply];
    *st = StateInfo{};

    std::istringstream iss{std::string(fen)};
    std::string board_part, side_part, castling_part, ep_part;
    if (!(iss >> board_part)) {
        return;
    }

    // piece placement is rank 8 down to 1 then file a to h
    int rank = 7;
    int file = 0;
    for (char ch : board_part) {
        if (ch == '/') {
            assert(file == 8);
            --rank;
            file = 0;
            continue;
        }
        if (ch >= '1' && ch <= '8') {
            file += ch - '0';
            continue;
        }
        const PieceType pt = char_to_piece_type(ch);
        if (pt != PieceType::None && rank >= 0 && rank < 8 && file >= 0 && file < 8) {
            const Color c = is_uppercase_ascii(ch) ? Color::White : Color::Black;
            const Square sq = make_square(file, rank);
            put_piece(make_piece(c, pt), sq);
            ++file;
        }
    }

    sideToMove = Color::White;
    if (iss >> side_part) {
        sideToMove = (side_part == "b") ? Color::Black : Color::White;
    }

    if (iss >> castling_part && castling_part != "-") {
        for (char c : castling_part) {
            switch (c) {
            case 'K':
                st->castlingRights |= 1 << 0;
                break;
            case 'Q':
                st->castlingRights |= 1 << 1;
                break;
            case 'k':
                st->castlingRights |= 1 << 2;
                break;
            case 'q':
                st->castlingRights |= 1 << 3;
                break;
            default:
                break;
            }
        }
    }

    if (iss >> ep_part && ep_part != "-") {
        st->epSquare = parse_square(ep_part);
    }

    std::string halfmove_part;
    if (iss >> halfmove_part) {
        try {
            st->halfMoveClock = static_cast<uint8_t>(std::stoi(halfmove_part));
        } catch (const std::exception&) {
            st->halfMoveClock = 0;
        }
    }

    update_checkers();
}

Bitboard Position::attackers_to(Square sq, Bitboard occ) const noexcept {
    const std::size_t s = to_index(sq);
    const Bitboard bishops = pieces[to_index(PieceType::Bishop)] | pieces[to_index(PieceType::Queen)];
    const Bitboard rooks = pieces[to_index(PieceType::Rook)] | pieces[to_index(PieceType::Queen)];

    const Bitboard white_pawns = attacks::pawn[to_index(Color::Black)][s] &
                                 pieces[to_index(PieceType::Pawn)] & colors[to_index(Color::White)];

    const Bitboard black_pawns = attacks::pawn[to_index(Color::White)][s] &
                                 pieces[to_index(PieceType::Pawn)] & colors[to_index(Color::Black)];

    return white_pawns | black_pawns | (attacks::knight[s] & pieces[to_index(PieceType::Knight)]) |
           (attacks::king[s] & pieces[to_index(PieceType::King)]) | (attacks::bishop(sq, occ) & bishops) |
           (attacks::rook(sq, occ) & rooks);
}

bool Position::is_square_attacked(Square sq, Color by) const noexcept {
    const Bitboard occ = colors[to_index(Color::White)] | colors[to_index(Color::Black)];
    return (attackers_to(sq, occ) & colors[to_index(by)]) != 0ULL;
}

void Position::put_piece(Piece pc, Square sq) noexcept {
    assert(pc != Piece::None);
    assert(sq >= 0 && sq < SquareCount);

    const Bitboard bb = square_bb(sq);
    pieces[to_index(type_of(pc))] |= bb;
    colors[to_index(color_of(pc))] |= bb;
    mailbox[to_index(sq)] = pc;
}

void Position::remove_piece(Square sq) noexcept {
    const Piece pc = mailbox[to_index(sq)];
    assert(pc != Piece::None && pc != Piece::Count);
    [[assume(pc != Piece::None && pc != Piece::Count)]];
    const Bitboard bb = square_bb(sq);
    pieces[to_index(type_of(pc))] &= ~bb;
    colors[to_index(color_of(pc))] &= ~bb;
    mailbox[to_index(sq)] = Piece::None;
}

void Position::move_piece(Square from, Square to) noexcept {
    const Piece pc = mailbox[to_index(from)];
    remove_piece(from);
    // captures are already removed atp
    put_piece(pc, to);
}

void Position::update_checkers() noexcept {
    const Color us = sideToMove;
    const Color them = (us == Color::White) ? Color::Black : Color::White;
    const Bitboard kings = pieces[to_index(PieceType::King)] & colors[to_index(us)];
    const Bitboard occ = colors[0] | colors[1];
    st->checkers = kings ? (attackers_to(lsb(kings), occ) & colors[to_index(them)]) : Bitboard{0};
}

void Position::make_move(Move m) {
    assert(ply + 1 < static_cast<int>(MAX_PLY));
    const Color us = sideToMove;
    const Piece moving = mailbox[to_index(m.from)];
    Piece captured = (m.type == MoveType::EnPassant) ? Piece::None : mailbox[to_index(m.to)];

    history[ply + 1] = *st;
    ++ply;
    st = &history[ply];
    st->epSquare = NoSquare;
    ++st->halfMoveClock;

    switch (m.type) {
    case MoveType::Normal:
    case MoveType::DoublePush:
        if (captured != Piece::None) {
            remove_piece(m.to);
        }
        move_piece(m.from, m.to);
        if (m.type == MoveType::DoublePush) {
            st->epSquare = make_square(file_of(m.from), (rank_of(m.from) + rank_of(m.to)) / 2);
        }
        break;
    case MoveType::EnPassant: {
        const Square cap = make_square(file_of(m.to), rank_of(m.from));
        captured = mailbox[to_index(cap)];
        remove_piece(cap);
        move_piece(m.from, m.to);
        break;
    }
    case MoveType::Castling: {
        const bool king_side = file_of(m.to) > file_of(m.from);
        const int r = rank_of(m.from);
        move_piece(m.from, m.to);
        move_piece(make_square(king_side ? 7 : 0, r), make_square(king_side ? 5 : 3, r));
        break;
    }
    case MoveType::Promotion:
        if (captured != Piece::None) {
            remove_piece(m.to);
        }
        remove_piece(m.from);
        put_piece(make_piece(us, m.promotion), m.to);
        break;
    }

    if (type_of(moving) == PieceType::Pawn || captured != Piece::None) {
        st->halfMoveClock = 0;
    }
    st->capturedPiece = captured;
    st->castlingRights &=
        static_cast<std::uint8_t>(castling_mask[to_index(m.from)] & castling_mask[to_index(m.to)]);

    sideToMove = (us == Color::White) ? Color::Black : Color::White;
    update_checkers();
}

void Position::unmake_move(Move m) {
    const Piece captured = st->capturedPiece;
    --ply;
    st = &history[ply];
    sideToMove = (sideToMove == Color::White) ? Color::Black : Color::White;
    const Color us = sideToMove;

    switch (m.type) {
    case MoveType::Normal:
    case MoveType::DoublePush:
        move_piece(m.to, m.from);
        if (captured != Piece::None) {
            put_piece(captured, m.to);
        }
        break;
    case MoveType::EnPassant:
        move_piece(m.to, m.from);
        put_piece(captured, make_square(file_of(m.to), rank_of(m.from)));
        break;
    case MoveType::Castling: {
        const bool king_side = file_of(m.to) > file_of(m.from);
        const int r = rank_of(m.from);
        move_piece(m.to, m.from);
        move_piece(make_square(king_side ? 5 : 3, r), make_square(king_side ? 7 : 0, r));
        break;
    }
    case MoveType::Promotion:
        remove_piece(m.to);
        put_piece(make_piece(us, PieceType::Pawn), m.from);
        if (captured != Piece::None) {
            put_piece(captured, m.to);
        }
        break;
    }
}
