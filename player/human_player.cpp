#include <iostream>
#include <stdexcept>
#include <string>

#include "human_player.hpp"
#include "undo_exception.hpp"

namespace reversi
{

CellPosition HumanPlayer::thinkNextMove(const Board& board)
{
	while (true) {
		std::cout << "Where? (座標例: d3 / 待った: matta) ";
		std::string position_str;
		std::cin >> position_str;

		// 「待った」コマンド: 盤面を戻すよう例外で通知する
		if (position_str == "matta") {
			throw UndoRequestedException{};
		}

		try {
			auto move = parseCellPosition(position_str);
			if (board.isLegalMove(move, getSide())) {
				return move;
			}
			std::cout << position_str << " is not a legal move!\n" << std::endl;
		} catch (const std::invalid_argument& ex) {
			std::cout << ex.what() << "\n" << std::endl;
			continue;
		}
	}
}

}  // namespace reversi
