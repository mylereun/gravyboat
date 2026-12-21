#include "../include/perft.hpp"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace {

struct PerftCase {
    const char* name;
    const char* fen;
    int depth; // run depths [1, depth]
    std::array<std::uint64_t, 5> expected;
};

// Chess Programming Wiki perft results page
constexpr std::array<PerftCase, 6> cases{{
    {"start", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 4,
        {20, 400, 8902, 197281, 4865609}},
    {"kiwipete", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 3,
        {48, 2039, 97862, 4085603, 0}},
    {"position 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, {14, 191, 2812, 43238, 674624}},
    {"position 4", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4,
        {6, 264, 9467, 422333, 0}},
    {"position 5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 3,
        {44, 1486, 62379, 2103487, 0}},
    {"position 6", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", 3,
        {46, 2079, 89890, 3894594, 0}},
}};

} // namespace

int main(int argc, char** argv) {
    // usage: test_perft "<fen>" <depth>
    if (argc >= 3) {
        Position pos;
        pos.set_fen(argv[1]);
        perft_divide(pos, std::atoi(argv[2]));
        return 0;
    }

    int failures = 0;
    for (const PerftCase& c : cases) {
        Position pos;
        pos.set_fen(c.fen);
        for (int d = 1; d <= c.depth; ++d) {
            const std::uint64_t got = perft(pos, d);
            const std::uint64_t want = c.expected[static_cast<std::size_t>(d - 1)];
            const bool ok = got == want;
            std::printf("%-10s depth %d: %llu %s\n", c.name, d, static_cast<unsigned long long>(got),
                ok ? "ok" : "MISMATCH");
            if (!ok) {
                std::printf("           expected %llu\n", static_cast<unsigned long long>(want));
                ++failures;
                break; // going deeper is useless if a lower depth is wrong
            }
        }
    }

    if (failures == 0) {
        std::puts("all perft tests passed");
    }
    return failures == 0 ? 0 : 1;
}
