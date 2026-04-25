#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

#include "board.hpp"
#include "player.hpp"
#include "player/bitboard.hpp"

namespace reversi
{

class MyAI2 : public Player
{
public:
    MyAI2(Side side);

    virtual CellPosition thinkNextMove(const Board& board) override;

private:
    static constexpr int TIME_LIMIT_MS = 2800;
    static constexpr int MAX_DEPTH = 60;
    static constexpr int SCORE_WIN  =  100000;
    static constexpr int SCORE_LOSE = -100000;
    static constexpr int SCORE_INF  =  999999;
    static constexpr int ENDGAME_DEPTH = 14;

    static const int POSITION_WEIGHTS[8][8];

    mutable bool time_up_;
    mutable std::chrono::steady_clock::time_point deadline_;

    // --- Zobrist ハッシュ ---
    uint64_t zobrist_black_[64];
    uint64_t zobrist_white_[64];
    uint64_t zobrist_side_;

    uint64_t computeHash(const BitBoard& bb, bool isBlackTurn) const;

    // --- 置換表 ---
    enum TTFlag : uint8_t { TT_EXACT, TT_LOWER, TT_UPPER };

    struct TTEntry {
        uint64_t hash;
        int16_t  depth;
        int32_t  score;
        TTFlag   flag;
        int8_t   best_move;
    };

    static constexpr size_t TT_SIZE = 1 << 20;
    mutable std::vector<TTEntry> tt_;

    int evaluate(const BitBoard& bb, bool myIsBlack) const;

    // アルファベータ探索 + 置換表
    int alphaBeta(const BitBoard& bb, int depth, int alpha, int beta,
                  bool isBlackTurn, bool myIsBlack) const;

    // 終盤完全読み
    int endgameSolve(const BitBoard& bb, int alpha, int beta,
                     bool isBlackTurn, bool myIsBlack) const;
};

}  // namespace reversi
