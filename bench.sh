#!/usr/bin/env bash
bin=./build/test_perft

run() {
    name=$1
    fen=$2
    depth=$3
    want=$4
    start=$(date +%s.%N)
    got=$($bin "$fen" "$depth" | tail -1 | awk '{print $3}')
    end=$(date +%s.%N)
    secs=$(echo "$end - $start" | bc -l)
    nps=$(echo "$got / $secs / 1000000" | bc -l)
    status=ok
    [ "$got" = "$want" ] || status="MISMATCH (want $want)"
    printf "%-10s d%s  %12s  %7.2fs  %6.2f Mnps  %s\n" "$name" "$depth" "$got" "$secs" "$nps" "$status"
}

run start "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" 6 119060324
run kiwipete "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1" 5 193690690
run pos3 "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1" 6 11030083
run pos4 "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1" 5 15833292
run pos5 "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8" 5 89941194
run pos6 "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10" 5 164075551
