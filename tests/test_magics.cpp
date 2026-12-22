#include "../include/attacks.hpp"
#include <cstdint>
#include <cstdio>

// checks every magic lookup against the ray walking reference for all 64 squares
// using empty, sparse and dense random occupancies
int main() {
    std::uint64_t s = 88172645463325252ULL;
    auto rnd = [&s]() noexcept {
        s ^= s << 13;
        s ^= s >> 7;
        s ^= s << 17;
        return s;
    };

    long mismatches = 0;
    long lookups = 0;

    for (int i = 0; i < 64; ++i) {
        const Square sq = static_cast<Square>(i);
        for (int n = 0; n < 100000; ++n) {
            Bitboard occ = rnd() & rnd(); // sparse
            if (n % 3 == 0) {
                occ = rnd(); // dense
            }
            if (n % 7 == 0) {
                occ = 0;
            }

            if (attacks::rook(sq, occ) != rook_attacks_slow(sq, occ)) {
                ++mismatches;
            }
            if (attacks::bishop(sq, occ) != bishop_attacks_slow(sq, occ)) {
                ++mismatches;
            }
            if (attacks::queen(sq, occ) != queen_attacks_slow(sq, occ)) {
                ++mismatches;
            }
            lookups += 3;
        }
    }

    if (mismatches != 0) {
        std::printf("magic mismatches: %ld of %ld lookups\n", mismatches, lookups);
        return 1;
    }

    std::puts("all magic tests passed");
    return 0;
}
