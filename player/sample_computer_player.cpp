#include <random>
#include <vector>

#include "sample_computer_player.hpp"

namespace reversi
{

CellPosition SampleComputerPlayer::thinkNextMove(const Board& board)
{
	auto legal_moves = board.getAllLegalMoves(getSide());

	// ランダムに合法手を選択する
	static std::mt19937 rng{std::random_device{}()};
	std::uniform_int_distribution<std::size_t> dist(0, legal_moves.size() - 1);
	return legal_moves.at(dist(rng));
}

}  // namespace reversi
