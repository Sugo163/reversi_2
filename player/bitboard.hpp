#pragma once

#include <cstdint>
#include <vector>
#include "../board.hpp"

namespace reversi
{

// -----------------------------------------------------------------------
// ビットボード表現
// bit i = マス (x = i%8, y = i/8) : a1=0, b1=1, ..., h8=63
// black : 黒石のビットマスク
// white : 白石のビットマスク
// -----------------------------------------------------------------------
struct BitBoard
{
    uint64_t black;
    uint64_t white;

    BitBoard() : black(0), white(0) {}
    BitBoard(uint64_t b, uint64_t w) : black(b), white(w) {}

    // NOTE: 端の列マスク（方向シフト時の折り返し防止用）
    static constexpr uint64_t NOT_A_FILE = 0xfefefefefefefefeULL; // x != 0
    static constexpr uint64_t NOT_H_FILE = 0x7f7f7f7f7f7f7f7fULL; // x != 7

    // Board クラスから変換
    static BitBoard fromBoard(const Board& board);

    // Board クラスへ変換
    Board toBoard() const;

    // 合法手を返す（1ビット = 1マス）
    uint64_t getLegalMoves(bool isBlack) const;

    // 指定マスで反転される相手石のビットマスクを返す
    uint64_t getFlips(int pos, bool isBlack) const;

    // 指定マスが合法手かどうか
    bool isLegalMove(int pos, bool isBlack) const;

    // 合法手を bit index の配列で返す
    std::vector<int> getLegalMoveList(bool isBlack) const;

    // pos に着手して反転を適用する
    void doMove(int pos, bool isBlack);

    bool hasLegalMove(bool isBlack) const
    {
        return getLegalMoves(isBlack) != 0;
    }

    bool isGameOver() const
    {
        return !hasLegalMove(true) && !hasLegalMove(false);
    }

    int countBlack() const { return __builtin_popcountll(black); }
    int countWhite() const { return __builtin_popcountll(white); }
    int countEmpty() const { return __builtin_popcountll(~(black | white)); }
};

} // namespace reversi
