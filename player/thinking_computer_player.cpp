#include <algorithm>
#include <chrono>
#include <iostream>
#include <limits>
#include <vector>

#include "thinking_computer_player.hpp"

namespace reversi
{

// -----------------------------------------------------------------------
// 位置価値テーブル
// 角(100点)が最重要、X打ち(-50)・C打ち(-20)は危険、辺・中央は低い価値
// -----------------------------------------------------------------------
constexpr int ThinkingComputerPlayer::TIME_LIMIT_MS;

const int ThinkingComputerPlayer::POSITION_WEIGHTS[Board::HEIGHT][Board::WIDTH] = {
    { 100, -20,  10,   5,   5,  10, -20,  100},
    { -20, -50,  -2,  -2,  -2,  -2, -50,  -20},
    {  10,  -2,  -1,  -1,  -1,  -1,  -2,   10},
    {   5,  -2,  -1,  -1,  -1,  -1,  -2,    5},
    {   5,  -2,  -1,  -1,  -1,  -1,  -2,    5},
    {  10,  -2,  -1,  -1,  -1,  -1,  -2,   10},
    { -20, -50,  -2,  -2,  -2,  -2, -50,  -20},
    { 100, -20,  10,   5,   5,  10, -20,  100},
};

// -----------------------------------------------------------------------
// 評価関数
// getSide() 視点のスコアを返す（正 = 有利）
// 要素: 位置価値の合計差 + Mobility差(x10)
// -----------------------------------------------------------------------
int ThinkingComputerPlayer::evaluate(const Board& board) const
{
    const Side my_side  = getSide();
    const Side opp_side = getOpponentSide(my_side);
    const CellState my_state  = getOwnState(my_side);
    const CellState opp_state = getOwnState(opp_side);

    int score = 0;

    // 位置価値の合計差
    for (int y = 0; y < Board::HEIGHT; ++y) {
        for (int x = 0; x < Board::WIDTH; ++x) {
            CellState cell = board.get({x, y});
            if (cell == my_state) {
                score += POSITION_WEIGHTS[y][x];
            } else if (cell == opp_state) {
                score -= POSITION_WEIGHTS[y][x];
            }
        }
    }

    // NOTE: Mobility（合法手数の差）は中盤で非常に重要
    const int my_moves  = static_cast<int>(board.getAllLegalMoves(my_side).size());
    const int opp_moves = static_cast<int>(board.getAllLegalMoves(opp_side).size());
    score += 10 * (my_moves - opp_moves);

    return score;
}

// -----------------------------------------------------------------------
// アルファベータ探索
// NOTE: 時間切れを検出したら time_up_ = true にして即座に戻る。
//       この場合の戻り値は不定なので呼び出し側が無視する。
// -----------------------------------------------------------------------
int ThinkingComputerPlayer::alphaBeta(
    const Board& board, int depth, int alpha, int beta, Side side) const
{
    // NOTE: 葉ノード・終局チェックの前に時間を確認する。
    //       時間切れなら探索を即打ち切る（戻り値は使われない）。
    if (std::chrono::steady_clock::now() >= deadline_) {
        time_up_ = true;
        return 0;
    }

    const auto moves = board.getAllLegalMoves(side);

    // -- 葉ノード or 終局 --
    if (moves.empty()) {
        const Side opp = getOpponentSide(side);
        if (board.getAllLegalMoves(opp).empty()) {
            // ゲーム終了: 石数で勝敗を判定
            const int my      = board.count(getOwnState(getSide()));
            const int opp_cnt = board.count(getOwnState(getOpponentSide(getSide())));
            if (my > opp_cnt) return SCORE_WIN;
            if (my < opp_cnt) return SCORE_LOSE;
            return 0;
        }
        // パス: 相手の手番で探索を続ける（深さは消費しない）
        return alphaBeta(board, depth, alpha, beta, getOpponentSide(side));
    }

    if (depth == 0) {
        return evaluate(board);
    }

    if (side == getSide()) {
        // 自分の手番: スコアを最大化する
        int best = -SCORE_INF;
        for (const auto& move : moves) {
            if (time_up_) return best;           // 時間切れなら即帰還
            Board next = board;
            next.placeDisk(move, side);
            int val = alphaBeta(next, depth - 1, alpha, beta, getOpponentSide(side));
            best  = std::max(best, val);
            alpha = std::max(alpha, best);
            if (alpha >= beta) break;             // ベータカット
        }
        return best;
    } else {
        // 相手の手番: スコアを最小化する
        int best = SCORE_INF;
        for (const auto& move : moves) {
            if (time_up_) return best;           // 時間切れなら即帰還
            Board next = board;
            next.placeDisk(move, side);
            int val = alphaBeta(next, depth - 1, alpha, beta, getOpponentSide(side));
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (alpha >= beta) break;             // アルファカット
        }
        return best;
    }
}

// -----------------------------------------------------------------------
// 反復深化 + 時間管理
// 締め切り時刻（deadline_）を設定し、時間が来たら現在の深さを打ち切る。
// 必ず「完全に読み切った最も深い深さ」の最善手を返す。
// -----------------------------------------------------------------------
CellPosition ThinkingComputerPlayer::thinkNextMove(const Board& board)
{
    using Clock = std::chrono::steady_clock;
    using Ms    = std::chrono::milliseconds;

    const auto start = Clock::now();
    deadline_ = start + Ms(TIME_LIMIT_MS);  // 締め切り時刻をセット

    const auto moves = board.getAllLegalMoves(getSide());
    CellPosition best_move = moves.front();  // フォールバック（深さ0の最善手）

    for (int depth = 1; depth <= MAX_DEPTH; ++depth) {
        time_up_ = false;  // 各深さの開始時にリセット

        CellPosition depth_best_move  = moves.front();
        int          depth_best_score = -SCORE_INF;

        for (const auto& move : moves) {
            if (time_up_) break;
            Board next = board;
            next.placeDisk(move, getSide());
            int score = alphaBeta(next, depth - 1, -SCORE_INF, SCORE_INF,
                                  getOpponentSide(getSide()));
            if (!time_up_ && score > depth_best_score) {
                depth_best_score = score;
                depth_best_move  = move;
            }
        }

        // NOTE: 時間切れで探索が途中で終わった深さの結果は使わない。
        //       1つ前の深さで得た best_move をそのまま返す。
        if (time_up_) {
            auto elapsed = std::chrono::duration_cast<Ms>(Clock::now() - start).count();
            std::cout << "[時間切れ] 深さ " << depth << " は未完了のため破棄 ("
                      << elapsed << "ms)" << std::endl;
            break;
        }

        // 完全に読み切れた深さの結果を採用する
        best_move = depth_best_move;

        auto elapsed = std::chrono::duration_cast<Ms>(Clock::now() - start).count();
        std::cout << "[思考中] 深さ " << depth
                  << ": 最善手 = " << best_move
                  << ", 形勢 = " << (depth_best_score >= 0 ? "+" : "")
                  << depth_best_score
                  << " (" << elapsed << "ms)"
                  << std::endl;
    }

    auto total = std::chrono::duration_cast<Ms>(Clock::now() - start).count();
    std::cout << "[決定] 最善手 = " << best_move
              << " (合計 " << total << "ms)" << std::endl;

    return best_move;
}

}  // namespace reversi
