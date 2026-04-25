#include "bitboard.hpp"

namespace reversi
{

BitBoard BitBoard::fromBoard(const Board& board)
{
    BitBoard bb;
    for (int y = 0; y < Board::HEIGHT; ++y) {
        for (int x = 0; x < Board::WIDTH; ++x) {
            int pos = y * 8 + x;
            CellState s = board.get({x, y});
            if      (s == CellState::BLACK) bb.black |= 1ULL << pos;
            else if (s == CellState::WHITE) bb.white |= 1ULL << pos;
        }
    }
    return bb;
}

Board BitBoard::toBoard() const
{
    Board board;
    for (int y = 0; y < Board::HEIGHT; ++y) {
        for (int x = 0; x < Board::WIDTH; ++x) {
            const int pos = y * 8 + x;
            const uint64_t bit = 1ULL << pos;
            if (black & bit) {
                board.set({x, y}, CellState::BLACK);
            } else if (white & bit) {
                board.set({x, y}, CellState::WHITE);
            } else {
                board.set({x, y}, CellState::EMPTY);
            }
        }
    }
    return board;
}

// NOTE: 各方向に相手石を "塗り広げ" て、空きマスに到達したら合法手とする
// 6回繰り返しで最大6枚を挟める（8×8盤面での最大）
uint64_t BitBoard::getLegalMoves(bool isBlack) const
{
    const uint64_t player   = isBlack ? black : white;
    const uint64_t opponent = isBlack ? white : black;
    const uint64_t empty    = ~(black | white);
    uint64_t moves = 0;
    uint64_t masked, f;

    // 右(+x): << 1, H列マスク
    // NOTE: player も NOT_H_FILE でマスクしないと H→A に折り返す
    masked = opponent & NOT_H_FILE;
    f  = masked & ((player & NOT_H_FILE) << 1);
    f |= masked & (f << 1); f |= masked & (f << 1);
    f |= masked & (f << 1); f |= masked & (f << 1);
    f |= masked & (f << 1);
    moves |= empty & (f << 1);

    // 左(-x): >> 1, A列マスク
    masked = opponent & NOT_A_FILE;
    f  = masked & ((player & NOT_A_FILE) >> 1);
    f |= masked & (f >> 1); f |= masked & (f >> 1);
    f |= masked & (f >> 1); f |= masked & (f >> 1);
    f |= masked & (f >> 1);
    moves |= empty & (f >> 1);

    // 下(+y): << 8
    masked = opponent;
    f  = masked & (player << 8);
    f |= masked & (f << 8); f |= masked & (f << 8);
    f |= masked & (f << 8); f |= masked & (f << 8);
    f |= masked & (f << 8);
    moves |= empty & (f << 8);

    // 上(-y): >> 8
    f  = masked & (player >> 8);
    f |= masked & (f >> 8); f |= masked & (f >> 8);
    f |= masked & (f >> 8); f |= masked & (f >> 8);
    f |= masked & (f >> 8);
    moves |= empty & (f >> 8);

    // 右下(+x,+y): << 9, H列マスク
    masked = opponent & NOT_H_FILE;
    f  = masked & ((player & NOT_H_FILE) << 9);
    f |= masked & (f << 9); f |= masked & (f << 9);
    f |= masked & (f << 9); f |= masked & (f << 9);
    f |= masked & (f << 9);
    moves |= empty & (f << 9);

    // 左下(-x,+y): << 7, A列マスク
    masked = opponent & NOT_A_FILE;
    f  = masked & ((player & NOT_A_FILE) << 7);
    f |= masked & (f << 7); f |= masked & (f << 7);
    f |= masked & (f << 7); f |= masked & (f << 7);
    f |= masked & (f << 7);
    moves |= empty & (f << 7);

    // 右上(+x,-y): >> 7, H列マスク
    masked = opponent & NOT_H_FILE;
    f  = masked & ((player & NOT_H_FILE) >> 7);
    f |= masked & (f >> 7); f |= masked & (f >> 7);
    f |= masked & (f >> 7); f |= masked & (f >> 7);
    f |= masked & (f >> 7);
    moves |= empty & (f >> 7);

    // 左上(-x,-y): >> 9, A列マスク
    masked = opponent & NOT_A_FILE;
    f  = masked & ((player & NOT_A_FILE) >> 9);
    f |= masked & (f >> 9); f |= masked & (f >> 9);
    f |= masked & (f >> 9); f |= masked & (f >> 9);
    f |= masked & (f >> 9);
    moves |= empty & (f >> 9);

    return moves;
}

uint64_t BitBoard::getFlips(int pos, bool isBlack) const
{
    const uint64_t player   = isBlack ? black : white;
    const uint64_t opponent = isBlack ? white : black;
    const uint64_t disk = 1ULL << pos;

    if ((disk & (black | white)) != 0) {
        return 0;
    }

    uint64_t flipped = 0;
    uint64_t temp;
    uint64_t t;

    // 右
    temp = 0; t = (disk & NOT_H_FILE) << 1;
    while (t & opponent) { temp |= t; t = (t & NOT_H_FILE) << 1; }
    if (t & player) flipped |= temp;

    // 左
    temp = 0; t = (disk & NOT_A_FILE) >> 1;
    while (t & opponent) { temp |= t; t = (t & NOT_A_FILE) >> 1; }
    if (t & player) flipped |= temp;

    // 下
    temp = 0; t = disk << 8;
    while (t & opponent) { temp |= t; t <<= 8; }
    if (t & player) flipped |= temp;

    // 上
    temp = 0; t = disk >> 8;
    while (t & opponent) { temp |= t; t >>= 8; }
    if (t & player) flipped |= temp;

    // 右下
    temp = 0; t = (disk & NOT_H_FILE) << 9;
    while (t & opponent) { temp |= t; t = (t & NOT_H_FILE) << 9; }
    if (t & player) flipped |= temp;

    // 左下
    temp = 0; t = (disk & NOT_A_FILE) << 7;
    while (t & opponent) { temp |= t; t = (t & NOT_A_FILE) << 7; }
    if (t & player) flipped |= temp;

    // 右上
    temp = 0; t = (disk & NOT_H_FILE) >> 7;
    while (t & opponent) { temp |= t; t = (t & NOT_H_FILE) >> 7; }
    if (t & player) flipped |= temp;

    // 左上
    temp = 0; t = (disk & NOT_A_FILE) >> 9;
    while (t & opponent) { temp |= t; t = (t & NOT_A_FILE) >> 9; }
    if (t & player) flipped |= temp;

    return flipped;
}

bool BitBoard::isLegalMove(int pos, bool isBlack) const
{
    if (pos < 0 || pos >= 64) {
        return false;
    }
    return getFlips(pos, isBlack) != 0;
}

std::vector<int> BitBoard::getLegalMoveList(bool isBlack) const
{
    uint64_t moves = getLegalMoves(isBlack);
    std::vector<int> result;
    while (moves != 0) {
        const int pos = __builtin_ctzll(moves);
        result.push_back(pos);
        moves &= (moves - 1);
    }
    return result;
}

// NOTE: 各方向に走査して挟まれた相手石を flipped に集め、まとめて反転する
void BitBoard::doMove(int pos, bool isBlack)
{
    if (pos < 0 || pos >= 64) {
        return;
    }

    const uint64_t disk = 1ULL << pos;
    const uint64_t flipped = getFlips(pos, isBlack);
    if (flipped == 0) {
        return;
    }

    uint64_t& player   = isBlack ? black : white;
    uint64_t& opponent = isBlack ? white : black;
    player   |= (disk | flipped);
    opponent &= ~flipped;
}

} // namespace reversi
