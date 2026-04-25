#pragma once

#include <chrono>

#include "board.hpp"
#include "player.hpp"

namespace reversi
{

// 思考エンジンAI
// - アルファベータ探索（反復深化）で最善手を探索する
// - 時間制限（TIME_LIMIT_MS）内で可能な限り深く探索する
// - 各深さの探索結果（最善手・形勢・経過時間）をリアルタイム表示する
// - main.cpp からは "./reversi thinking human" などで呼び出す
class ThinkingComputerPlayer : public Player
{
public:
    ThinkingComputerPlayer(Side side) : Player(side), time_up_(false) {}

    virtual CellPosition thinkNextMove(const Board& board) override;

private:
    // 思考時間の上限（大会ルール: 3秒以内。余裕を見て 2800ms に設定）
    static constexpr int TIME_LIMIT_MS = 2800;

    // 反復深化の深さ上限（時間が先に切れるので実質は時間で決まる）
    static constexpr int MAX_DEPTH = 60;

    // ゲーム終了時のスコア
    static constexpr int SCORE_WIN  =  100000;
    static constexpr int SCORE_LOSE = -100000;
    static constexpr int SCORE_INF  =  999999;

    // 位置価値テーブル [y][x]
    static const int POSITION_WEIGHTS[Board::HEIGHT][Board::WIDTH];

    // 時間切れフラグ（alphaBeta 内部からセットされる）
    mutable bool time_up_;

    // 今回の思考の締め切り時刻
    mutable std::chrono::steady_clock::time_point deadline_;

    // 評価関数: getSide() 視点のスコアを返す（正 = 有利、負 = 不利）
    int evaluate(const Board& board) const;

    // アルファベータ探索
    // board  : 現在の盤面
    // depth  : 残り探索深さ
    // alpha  : アルファ値（最大化プレイヤーの保証下限）
    // beta   : ベータ値（最小化プレイヤーの保証上限）
    // side   : 現在の手番プレイヤー
    // 戻り値 : getSide() 視点のスコア（time_up_ のときは不定）
    int alphaBeta(const Board& board, int depth, int alpha, int beta, Side side) const;
};

}  // namespace reversi
