#include "../include/attacks.hpp"
#include <bit>
#include <cstdio>
#include <initializer_list>

namespace {

inline constexpr Bitboard sq_bb(Square sq) noexcept {
    return 1ULL << to_index(sq);
}

inline constexpr Bitboard squares_bb(std::initializer_list<Square> list) noexcept {
    Bitboard bb = 0ULL;
    for (Square sq : list) {
        bb |= sq_bb(sq);
    }
    return bb;
}

// pawn attacks
static_assert(attacks::pawn[to_index(Color::White)][to_index(Square::A1)] == sq_bb(Square::B2));
static_assert(attacks::pawn[to_index(Color::White)][to_index(Square::H1)] == sq_bb(Square::G2));
static_assert(
    attacks::pawn[to_index(Color::White)][to_index(Square::E4)] == squares_bb({Square::D5, Square::F5}));

static_assert(attacks::pawn[to_index(Color::Black)][to_index(Square::H8)] == sq_bb(Square::G7));
static_assert(attacks::pawn[to_index(Color::Black)][to_index(Square::A8)] == sq_bb(Square::B7));
static_assert(
    attacks::pawn[to_index(Color::Black)][to_index(Square::E5)] == squares_bb({Square::D4, Square::F4}));

// knight attacks
static_assert(attacks::knight[to_index(Square::A1)] == squares_bb({Square::B3, Square::C2}));
static_assert(attacks::knight[to_index(Square::H8)] == squares_bb({Square::G6, Square::F7}));
static_assert(
    attacks::knight[to_index(Square::E4)] == squares_bb({Square::D6, Square::F6, Square::G5, Square::G3,
                                                 Square::F2, Square::D2, Square::C3, Square::C5}));
static_assert(std::popcount(attacks::knight[to_index(Square::E4)]) == 8);
static_assert(std::popcount(attacks::knight[to_index(Square::A1)]) == 2);

// king attacks
static_assert(attacks::king[to_index(Square::A1)] == squares_bb({Square::A2, Square::B1, Square::B2}));
static_assert(attacks::king[to_index(Square::H8)] == squares_bb({Square::H7, Square::G8, Square::G7}));
static_assert(
    attacks::king[to_index(Square::E4)] == squares_bb({Square::D5, Square::E5, Square::F5, Square::D4,
                                               Square::F4, Square::D3, Square::E3, Square::F3}));
static_assert(std::popcount(attacks::king[to_index(Square::E4)]) == 8);
static_assert(std::popcount(attacks::king[to_index(Square::A1)]) == 3);

// symmetry across all 64 squares for symmetric leapers
consteval bool check_symmetry() noexcept {
    for (std::size_t a = 0; a < 64; ++a) {
        for (std::size_t b = 0; b < 64; ++b) {
            const Bitboard bb_a = 1ULL << a;
            const Bitboard bb_b = 1ULL << b;

            const bool knight_ab = (attacks::knight[a] & bb_b) != 0;
            const bool knight_ba = (attacks::knight[b] & bb_a) != 0;
            if (knight_ab != knight_ba) {
                return false;
            }

            const bool king_ab = (attacks::king[a] & bb_b) != 0;
            const bool king_ba = (attacks::king[b] & bb_a) != 0;
            if (king_ab != king_ba) {
                return false;
            }
        }
    }
    return true;
}

// rook attacks (empty board)
static_assert(rook_attacks_slow(Square::A1, 0ULL) ==
              squares_bb({Square::A2, Square::A3, Square::A4, Square::A5, Square::A6, Square::A7, Square::A8,
                  Square::B1, Square::C1, Square::D1, Square::E1, Square::F1, Square::G1, Square::H1}));
static_assert(std::popcount(rook_attacks_slow(Square::E4, 0ULL)) == 14);

// rook attacks (blockers: inclusive capture, no jumping)
static_assert(rook_attacks_slow(Square::E4, squares_bb({Square::E6, Square::B4})) ==
              squares_bb({Square::E5, Square::E6, Square::E3, Square::E2, Square::E1, Square::F4, Square::G4,
                  Square::H4, Square::D4, Square::C4, Square::B4}));

// bishop attacks (empty board)
static_assert(bishop_attacks_slow(Square::A1, 0ULL) == squares_bb({Square::B2, Square::C3, Square::D4, Square::E5,
                                                       Square::F6, Square::G7, Square::H8}));
static_assert(std::popcount(bishop_attacks_slow(Square::E4, 0ULL)) == 13);

// bishop attacks (blockers & no file-wrapping)
static_assert(bishop_attacks_slow(Square::E4, squares_bb({Square::G6, Square::C2})) ==
              squares_bb({Square::F5, Square::G6, Square::D5, Square::C6, Square::B7, Square::A8, Square::F3,
                  Square::G2, Square::H1, Square::D3, Square::C2}));

// queen attacks (union of rook & bishop + occupancy consistency)
static_assert(queen_attacks_slow(Square::E4, 0ULL) ==
              (rook_attacks_slow(Square::E4, 0ULL) | bishop_attacks_slow(Square::E4, 0ULL)));
static_assert(std::popcount(queen_attacks_slow(Square::E4, 0ULL)) == 27);

// sliding symmetry & queen invariant across all 64 squares on an empty board
consteval bool check_sliding_invariants() noexcept {
    for (std::size_t a = 0; a < 64; ++a) {
        const auto sq_a = static_cast<Square>(a);
        const Bitboard bb_a = 1ULL << a;
        const Bitboard rook_a = rook_attacks_slow(sq_a, 0ULL);
        const Bitboard bishop_a = bishop_attacks_slow(sq_a, 0ULL);
        const Bitboard queen_a = queen_attacks_slow(sq_a, 0ULL);

        if (queen_a != (rook_a | bishop_a)) {
            return false;
        }
        if ((rook_a & bishop_a) != 0ULL) {
            return false;
        }

        for (std::size_t b = 0; b < 64; ++b) {
            const auto sq_b = static_cast<Square>(b);
            const Bitboard bb_b = 1ULL << b;

            const bool rook_ab = (rook_a & bb_b) != 0ULL;
            const bool rook_ba = (rook_attacks_slow(sq_b, 0ULL) & bb_a) != 0ULL;
            if (rook_ab != rook_ba) {
                return false;
            }

            const bool bishop_ab = (bishop_a & bb_b) != 0ULL;
            const bool bishop_ba = (bishop_attacks_slow(sq_b, 0ULL) & bb_a) != 0ULL;
            if (bishop_ab != bishop_ba) {
                return false;
            }
        }
    }
    return true;
}

static_assert(check_sliding_invariants());
static_assert(check_symmetry());

} // namespace

int main() {
    std::puts("all attack tests passed");
    return 0;
}
