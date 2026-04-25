#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "my_ai.hpp"

namespace reversi
{

constexpr int MyAI::TIME_LIMIT_MS;

const int MyAI::POSITION_WEIGHTS[8][8] = {
    { 100, -20,  10,   5,   5,  10, -20,  100},
    { -20, -50,  -2,  -2,  -2,  -2, -50,  -20},
    {  10,  -2,  -1,  -1,  -1,  -1,  -2,   10},
    {   5,  -2,  -1,  -1,  -1,  -1,  -2,    5},
    {   5,  -2,  -1,  -1,  -1,  -1,  -2,    5},
    {  10,  -2,  -1,  -1,  -1,  -1,  -2,   10},
    { -20, -50,  -2,  -2,  -2,  -2, -50,  -20},
    { 100, -20,  10,   5,   5,  10, -20,  100},
};

static constexpr uint64_t CORNER_MASK = (1ULL << 0) | (1ULL << 7) | (1ULL << 56) | (1ULL << 63);

struct CornerAdj {
    uint64_t corner;
    uint64_t danger;
};

static constexpr CornerAdj CORNER_ADJ[4] = {
    { 1ULL << 0,  (1ULL << 1) | (1ULL << 8) | (1ULL << 9) },
    { 1ULL << 7,  (1ULL << 6) | (1ULL << 15) | (1ULL << 14) },
    { 1ULL << 56, (1ULL << 57) | (1ULL << 48) | (1ULL << 49) },
    { 1ULL << 63, (1ULL << 62) | (1ULL << 55) | (1ULL << 54) },
};

static inline int movePriority(int pos)
{
    int x = pos % 8, y = pos / 8;
    if ((x == 0 || x == 7) && (y == 0 || y == 7)) return 100;
    if ((x == 0 || x == 7) && (y == 1 || y == 6)) return -10;
    if ((x == 1 || x == 6) && (y == 0 || y == 7)) return -10;
    if ((x == 1 || x == 6) && (y == 1 || y == 6)) return -20;
    if (x == 0 || x == 7 || y == 0 || y == 7) return 10;
    return 0;
}

static void sortMoves(std::vector<int>& moves, int best_move)
{
    std::sort(moves.begin(), moves.end(), [best_move](int a, int b) {
        if (a == best_move) return true;
        if (b == best_move) return false;
        return movePriority(a) > movePriority(b);
    });
}

static int countStableDisks(uint64_t my_board)
{
    uint64_t stable = 0;

    for (int corner = 0; corner < 4; ++corner) {
        uint64_t corner_bit = CORNER_ADJ[corner].corner;
        if (!(my_board & corner_bit)) continue;

        stable |= corner_bit;
        int cx = (corner & 1) ? 7 : 0;
        int cy = (corner & 2) ? 7 : 0;
        int dx_h = (corner & 1) ? -1 : 1;
        int dy_v = (corner & 2) ? -1 : 1;

        for (int x = cx + dx_h; x >= 0 && x < 8; x += dx_h) {
            uint64_t bit = 1ULL << (cy * 8 + x);
            if (my_board & bit) stable |= bit;
            else break;
        }
        for (int y = cy + dy_v; y >= 0 && y < 8; y += dy_v) {
            uint64_t bit = 1ULL << (y * 8 + cx);
            if (my_board & bit) stable |= bit;
            else break;
        }
    }

    return __builtin_popcountll(stable);
}

// --- コンストラクタ: Zobrist 初期化 ---
MyAI::MyAI(Side side) : Player(side), time_up_(false), tt_(TT_SIZE)
{
    uint64_t seed = 0x12345678ABCDEF01ULL;
    auto next_rand = [&seed]() -> uint64_t {
        seed ^= seed << 13;
        seed ^= seed >> 7;
        seed ^= seed << 17;
        return seed;
    };

    for (int i = 0; i < 64; ++i) {
        zobrist_black_[i] = next_rand();
        zobrist_white_[i] = next_rand();
    }
    zobrist_side_ = next_rand();
}

uint64_t MyAI::computeHash(const BitBoard& bb, bool isBlackTurn) const
{
    uint64_t h = 0;
    uint64_t tmp;

    tmp = bb.black;
    while (tmp) {
        h ^= zobrist_black_[__builtin_ctzll(tmp)];
        tmp &= tmp - 1;
    }
    tmp = bb.white;
    while (tmp) {
        h ^= zobrist_white_[__builtin_ctzll(tmp)];
        tmp &= tmp - 1;
    }

    if (isBlackTurn) h ^= zobrist_side_;
    return h;
}

int MyAI::evaluate(const BitBoard& bb, bool myIsBlack) const
{
    const uint64_t my_board  = myIsBlack ? bb.black : bb.white;
    const uint64_t opp_board = myIsBlack ? bb.white : bb.black;
    const int empty_count = 64 - __builtin_popcountll(my_board | opp_board);

    int score = 0;
    bool is_endgame = (empty_count <= 15);

    if (is_endgame) {
        int my_cnt  = __builtin_popcountll(my_board);
        int opp_cnt = __builtin_popcountll(opp_board);
        score += 15 * (my_cnt - opp_cnt);
    }

    // 位置価値
    uint64_t tmp;
    tmp = my_board;
    while (tmp) {
        int pos = __builtin_ctzll(tmp);
        score += POSITION_WEIGHTS[pos / 8][pos % 8];
        tmp &= tmp - 1;
    }
    tmp = opp_board;
    while (tmp) {
        int pos = __builtin_ctzll(tmp);
        score -= POSITION_WEIGHTS[pos / 8][pos % 8];
        tmp &= tmp - 1;
    }

    // 角隣接補正
    for (int i = 0; i < 4; ++i) {
        uint64_t corner = CORNER_ADJ[i].corner;
        uint64_t danger = CORNER_ADJ[i].danger;
        if (my_board & corner) {
            score += __builtin_popcountll(my_board & danger) * 30;
        } else if (opp_board & corner) {
            score -= __builtin_popcountll(opp_board & danger) * 30;
        }
    }

    // Mobility
    int my_moves  = __builtin_popcountll(bb.getLegalMoves(myIsBlack));
    int opp_moves = __builtin_popcountll(bb.getLegalMoves(!myIsBlack));
    score += (is_endgame ? 5 : 15) * (my_moves - opp_moves);

    // 確定石
    score += 20 * (countStableDisks(my_board) - countStableDisks(opp_board));

    // 角ボーナス
    score += 50 * (__builtin_popcountll(my_board & CORNER_MASK) -
                   __builtin_popcountll(opp_board & CORNER_MASK));

    return score;
}

// NOTE: アルファベータ + 置換表
int MyAI::alphaBeta(const BitBoard& bb, int depth, int alpha, int beta,
                    bool isBlackTurn, bool myIsBlack) const
{
    if (std::chrono::steady_clock::now() >= deadline_) {
        time_up_ = true;
        return 0;
    }

    // --- 置換表参照 ---
    uint64_t hash = computeHash(bb, isBlackTurn);
    size_t tt_idx = hash & (TT_SIZE - 1);
    const TTEntry& tte = tt_[tt_idx];
    int tt_best_move = -1;

    if (tte.hash == hash && tte.depth >= depth) {
        if (tte.flag == TT_EXACT) return tte.score;
        if (tte.flag == TT_LOWER && tte.score > alpha) alpha = tte.score;
        if (tte.flag == TT_UPPER && tte.score < beta)  beta  = tte.score;
        if (alpha >= beta) return tte.score;
    }
    if (tte.hash == hash) {
        tt_best_move = tte.best_move;
    }

    uint64_t legal = bb.getLegalMoves(isBlackTurn);

    if (legal == 0) {
        uint64_t opp_legal = bb.getLegalMoves(!isBlackTurn);
        if (opp_legal == 0) {
            int my_cnt  = myIsBlack ? bb.countBlack() : bb.countWhite();
            int opp_cnt = myIsBlack ? bb.countWhite() : bb.countBlack();
            if (my_cnt > opp_cnt) return SCORE_WIN + (my_cnt - opp_cnt);
            if (my_cnt < opp_cnt) return SCORE_LOSE - (opp_cnt - my_cnt);
            return 0;
        }
        return alphaBeta(bb, depth, alpha, beta, !isBlackTurn, myIsBlack);
    }

    if (depth == 0) {
        return evaluate(bb, myIsBlack);
    }

    // NOTE: 残り空きマスが少なければ完全読みへ切り替え
    int empties = bb.countEmpty();
    if (empties <= ENDGAME_DEPTH && depth >= empties) {
        return endgameSolve(bb, alpha, beta, isBlackTurn, myIsBlack);
    }

    // Move Ordering
    std::vector<int> move_list;
    uint64_t tmp = legal;
    while (tmp) {
        move_list.push_back(__builtin_ctzll(tmp));
        tmp &= tmp - 1;
    }
    if (tt_best_move >= 0) {
        sortMoves(move_list, tt_best_move);
    } else {
        std::sort(move_list.begin(), move_list.end(), [](int a, int b) {
            return movePriority(a) > movePriority(b);
        });
    }

    bool isMyTurn = (isBlackTurn == myIsBlack);
    int orig_alpha = alpha;
    int best_score = isMyTurn ? -SCORE_INF : SCORE_INF;
    int best_move  = move_list.front();

    for (int pos : move_list) {
        if (time_up_) return best_score;
        BitBoard next = bb;
        next.doMove(pos, isBlackTurn);
        int val = alphaBeta(next, depth - 1, alpha, beta, !isBlackTurn, myIsBlack);

        if (isMyTurn) {
            if (val > best_score) {
                best_score = val;
                best_move  = pos;
            }
            alpha = std::max(alpha, best_score);
        } else {
            if (val < best_score) {
                best_score = val;
                best_move  = pos;
            }
            beta = std::min(beta, best_score);
        }
        if (alpha >= beta) break;
    }

    // 置換表書き込み
    if (!time_up_) {
        TTEntry entry;
        entry.hash = hash;
        entry.depth = static_cast<int16_t>(depth);
        entry.score = best_score;
        entry.best_move = static_cast<int8_t>(best_move);

        if (isMyTurn) {
            if (best_score <= orig_alpha)  entry.flag = TT_UPPER;
            else if (best_score >= beta)   entry.flag = TT_LOWER;
            else                           entry.flag = TT_EXACT;
        } else {
            if (best_score >= beta)        entry.flag = TT_LOWER;
            else if (best_score <= orig_alpha) entry.flag = TT_UPPER;
            else                           entry.flag = TT_EXACT;
        }

        tt_[tt_idx] = entry;
    }

    return best_score;
}

// NOTE: 終盤完全読み
int MyAI::endgameSolve(const BitBoard& bb, int alpha, int beta,
                       bool isBlackTurn, bool myIsBlack) const
{
    if (std::chrono::steady_clock::now() >= deadline_) {
        time_up_ = true;
        return 0;
    }

    uint64_t legal = bb.getLegalMoves(isBlackTurn);

    if (legal == 0) {
        uint64_t opp_legal = bb.getLegalMoves(!isBlackTurn);
        if (opp_legal == 0) {
            int my_cnt  = myIsBlack ? bb.countBlack() : bb.countWhite();
            int opp_cnt = myIsBlack ? bb.countWhite() : bb.countBlack();
            if (my_cnt > opp_cnt) return SCORE_WIN + (my_cnt - opp_cnt);
            if (my_cnt < opp_cnt) return SCORE_LOSE - (opp_cnt - my_cnt);
            return 0;
        }
        return endgameSolve(bb, alpha, beta, !isBlackTurn, myIsBlack);
    }

    // Move Ordering + TT
    std::vector<int> move_list;
    uint64_t tmp = legal;
    while (tmp) {
        move_list.push_back(__builtin_ctzll(tmp));
        tmp &= tmp - 1;
    }

    uint64_t hash = computeHash(bb, isBlackTurn);
    size_t tt_idx = hash & (TT_SIZE - 1);
    int tt_best = (tt_[tt_idx].hash == hash) ? tt_[tt_idx].best_move : -1;
    if (tt_best >= 0) {
        sortMoves(move_list, tt_best);
    } else {
        std::sort(move_list.begin(), move_list.end(), [](int a, int b) {
            return movePriority(a) > movePriority(b);
        });
    }

    bool isMyTurn = (isBlackTurn == myIsBlack);
    int orig_alpha = alpha;
    int best_score = isMyTurn ? -SCORE_INF : SCORE_INF;
    int best_move  = move_list.front();

    for (int pos : move_list) {
        if (time_up_) return best_score;
        BitBoard next = bb;
        next.doMove(pos, isBlackTurn);
        int val = endgameSolve(next, alpha, beta, !isBlackTurn, myIsBlack);

        if (isMyTurn) {
            if (val > best_score) { best_score = val; best_move = pos; }
            alpha = std::max(alpha, best_score);
        } else {
            if (val < best_score) { best_score = val; best_move = pos; }
            beta = std::min(beta, best_score);
        }
        if (alpha >= beta) break;
    }

    if (!time_up_) {
        TTEntry entry;
        entry.hash = hash;
        entry.depth = static_cast<int16_t>(64);
        entry.score = best_score;
        entry.best_move = static_cast<int8_t>(best_move);
        if (isMyTurn) {
            if (best_score <= orig_alpha)  entry.flag = TT_UPPER;
            else if (best_score >= beta)   entry.flag = TT_LOWER;
            else                           entry.flag = TT_EXACT;
        } else {
            if (best_score >= beta)        entry.flag = TT_LOWER;
            else if (best_score <= orig_alpha) entry.flag = TT_UPPER;
            else                           entry.flag = TT_EXACT;
        }
        tt_[tt_idx] = entry;
    }

    return best_score;
}

CellPosition MyAI::thinkNextMove(const Board& board)
{
    using Clock = std::chrono::steady_clock;
    using Ms    = std::chrono::milliseconds;

    const auto start = Clock::now();
    deadline_ = start + Ms(TIME_LIMIT_MS);

    BitBoard bb = BitBoard::fromBoard(board);
    bool myIsBlack = (getSide() == Side::BLACK);

    auto move_list = bb.getLegalMoveList(myIsBlack);
    int best_pos = move_list.front();

    std::fill(tt_.begin(), tt_.end(), TTEntry{0, 0, 0, TT_EXACT, -1});

    sortMoves(move_list, -1);

    for (int depth = 1; depth <= MAX_DEPTH; ++depth) {
        time_up_ = false;

        int depth_best_pos   = move_list.front();
        int depth_best_score = -SCORE_INF;

        for (int pos : move_list) {
            if (time_up_) break;
            BitBoard next = bb;
            next.doMove(pos, myIsBlack);
            int score = alphaBeta(next, depth - 1, -SCORE_INF, SCORE_INF,
                                  !myIsBlack, myIsBlack);
            if (!time_up_ && score > depth_best_score) {
                depth_best_score = score;
                depth_best_pos   = pos;
            }
        }

        if (time_up_) {
            auto elapsed = std::chrono::duration_cast<Ms>(Clock::now() - start).count();
            std::cout << "[MyAI 時間切れ] 深さ " << depth << " 未完了 ("
                      << elapsed << "ms)" << std::endl;
            break;
        }

        best_pos = depth_best_pos;
        sortMoves(move_list, best_pos);

        auto elapsed = std::chrono::duration_cast<Ms>(Clock::now() - start).count();
        int bx = best_pos % 8, by = best_pos / 8;
        std::cout << "[MyAI] 深さ " << depth
                  << ": 最善手 = " << static_cast<char>('a' + bx) << (by + 1)
                  << ", 形勢 = " << (depth_best_score >= 0 ? "+" : "")
                  << depth_best_score
                  << " (" << elapsed << "ms)" << std::endl;
    }

    CellPosition result;
    result.x = best_pos % 8;
    result.y = best_pos / 8;

    auto total = std::chrono::duration_cast<Ms>(Clock::now() - start).count();
    std::cout << "[MyAI 決定] " << result << " (合計 " << total << "ms)" << std::endl;

    return result;
}

}  // namespace reversi
