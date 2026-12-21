#include "position.hpp"
#include "attacks.hpp"
#include <cassert>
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

    auto place_piece = [&](Color c, PieceType pt, Square sq) {
        const Piece pc = make_piece(c, pt);
        pieces[to_index(pt)] |= square_bb(sq);
        colors[to_index(c)] |= square_bb(sq);
        mailbox[to_index(sq)] = pc;
    };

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
            place_piece(c, pt, sq);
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
