#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

#include "bitboard.hpp"
#include "board.hpp"
#include "player.hpp"

namespace reversi
{

// -----------------------------------------------------------------------
// 世界最強クラスを目指すオセロAI
//
// 実装要素:
//  1. ビットボード（合法手生成・着手をビット演算で高速化）
//  2. アルファベータ探索 + 反復深化 + 時間管理（3秒以内）
//  3. 置換表（Zobristハッシュ + 直接マップ型テーブル）
//  4. 手の順序付け（置換表最善手 → 角 → 位置価値降順）
//  5. 終盤完全読み（空きマス ≤ ENDGAME_DEPTH で石差最大化）
//  6. 評価関数（位置価値 + Mobility + フロンティア石）
// -----------------------------------------------------------------------
class StrongComputerPlayer : public Player
{
public:
    StrongComputerPlayer(Side side);

    virtual CellPosition thinkNextMove(const Board& board) override;

private:
    // --- 定数 ---
    static constexpr int  TIME_LIMIT_MS   = 2800;  // 思考時間上限 (ms)
    static constexpr int  MAX_DEPTH       = 60;    // 反復深化の上限（時間で打ち切る）
    static constexpr int  ENDGAME_DEPTH   = 16;    // 完全読みに切り替える残り空きマス数
    static constexpr int  SCORE_INF       = 999999;
    static constexpr int  SCORE_WIN       = 100000;
    static constexpr int  SCORE_LOSE      = -100000;
    static constexpr std::size_t TT_SIZE  = 1u << 21; // 置換表エントリ数（2M）

    // --- 置換表エントリ ---
    enum TTFlag : uint8_t { TT_INVALID = 0, TT_EXACT, TT_LOWER, TT_UPPER };
    struct TTEntry {
        uint64_t key   = 0;
        int      score = 0;
        int      depth = -1;
        TTFlag   flag  = TT_INVALID;
        int8_t   move  = -1;  // bit位置。-1=なし
    };

    // --- メンバ変数 ---
    mutable bool      time_up_;
    mutable std::chrono::steady_clock::time_point deadline_;
    mutable std::vector<TTEntry> tt_;

    uint64_t zobrist_black_[64];
    uint64_t zobrist_white_[64];
    uint64_t zobrist_side_;

    // --- 位置価値テーブル [bit位置] ---
    static const int POSITION_WEIGHTS[64];

    // --- 内部メソッド ---
    void    initZobrist();
    uint64_t computeHash(const BitBoard& bb, bool isBlack) const;

    // 評価関数（isBlack 視点のスコア）
    int evaluate(const BitBoard& bb, bool isBlack) const;

    // 手の並び替え（優先度の高い手を先に）
    std::vector<int> orderMoves(uint64_t moves, int tt_move) const;

    // 中盤アルファベータ探索
    int alphaBeta(const BitBoard& bb, uint64_t hash, int depth,
                  int alpha, int beta, bool isBlack) const;

    // 終盤完全読み（石差を最大化）
    int solveEndgame(const BitBoard& bb, int alpha, int beta, bool isBlack) const;
};

} // namespace reversi
