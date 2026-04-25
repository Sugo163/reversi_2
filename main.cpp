#include <array>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "board.hpp"
#include "option_parser.hpp"
#include "player.hpp"
#include "player/human_player.hpp"
#include "player/sample_computer_player.hpp"
#include "player/thinking_computer_player.hpp"
#include "player/my_ai.hpp"
#include "player/my_ai_2.hpp"
#include "player/undo_exception.hpp"

int main(int argc, char* argv[])
{
    using namespace reversi;

    // 利用可能なプレイヤーの種類を登録する
    const std::unordered_map<std::string, std::function<std::unique_ptr<Player>(Side)>> player_types = {
        {"human",    [](Side side) { return std::make_unique<HumanPlayer>(side); }},
        {"sample",   [](Side side) { return std::make_unique<SampleComputerPlayer>(side); }},
        {"thinking", [](Side side) { return std::make_unique<ThinkingComputerPlayer>(side); }},
        {"myai",     [](Side side) { return std::make_unique<MyAI>(side); }},
        {"myai2",    [](Side side) { return std::make_unique<MyAI2>(side); }},
    };

    auto command_line_params = parseCommandLineOptions(argc, argv, player_types);

    std::array<std::unique_ptr<Player>, 2> players;
    players.at(static_cast<std::size_t>(Side::BLACK)) = std::move(command_line_params.black_player);
    players.at(static_cast<std::size_t>(Side::WHITE)) = std::move(command_line_params.white_player);

    Board board;
    Side  turn = Side::BLACK;
    int   consecutive_passes = 0;

    // 待った用の履歴: 実際に着手した直前の (盤面, 手番) を記録する
    std::vector<std::pair<Board, Side>> move_history;

    // -----------------------------------------------------------------------
    // メインゲームループ
    // -----------------------------------------------------------------------
    while (true) {
        std::cout << board << "\n" << std::endl;

        // 課題1: 空きマスがなくなったら終局
        if (board.count(CellState::EMPTY) == 0) {
            break;
        }

        const auto legal_moves = board.getAllLegalMoves(turn);

        // 課題3: 合法手なし = パス。連続2回のパスで終局
        if (legal_moves.empty()) {
            ++consecutive_passes;
            if (consecutive_passes >= 2) {
                std::cout << "黒白ともに合法手がないので終局します。\n" << std::endl;
                break;
            }
            std::cout << "turn = " << turn << ", move = Pass\n" << std::endl;
            turn = getOpponentSide(turn);
            continue;
        }
        consecutive_passes = 0;

        auto& turn_player = *players.at(static_cast<std::size_t>(turn));

        // プレイヤーから次の手を受け取る（待った例外が来る場合がある）
        CellPosition move;
        try {
            move = turn_player.thinkNextMove(board);
        } catch (const UndoRequestedException&) {
            // ---------------------------------------------------------------
            // 待った処理: move_history を2つ分巻き戻す
            // 自分の前回の手 + 相手の前回の手 を取り消す
            // ---------------------------------------------------------------
            if (move_history.size() >= 2) {
                move_history.pop_back();                   // 相手の直近の手を取り消す
                board = move_history.back().first;         // 自分の直近の手の直前の盤面へ
                turn  = move_history.back().second;        // 手番も元に戻す
                move_history.pop_back();
                consecutive_passes = 0;
                std::cout << "<<< 待った! 2手前に戻りました >>>\n" << std::endl;
            } else if (move_history.size() == 1) {
                board = move_history.back().first;
                turn  = move_history.back().second;
                move_history.pop_back();
                consecutive_passes = 0;
                std::cout << "<<< 待った! 1手前に戻りました >>>\n" << std::endl;
            } else {
                std::cout << "これ以上戻れません。\n" << std::endl;
            }
            continue;
        }

        if (!board.isLegalMove(move, turn)) {
            std::cout << "turn = " << turn << ", illegal move = " << move << std::endl;
            std::exit(1);
        }

        std::cout << "turn = " << turn << ", move = " << move << "\n" << std::endl;

        // 着手前の状態を履歴に保存してから盤面を更新する
        move_history.push_back({board, turn});
        board.placeDisk(move, turn);
        turn = getOpponentSide(turn);
    }

    // -----------------------------------------------------------------------
    // 課題1: 対局終了後の勝敗判定・表示
    // -----------------------------------------------------------------------
    std::cout << board << "\n" << std::endl;

    const int count_black = board.count(CellState::BLACK);
    const int count_white = board.count(CellState::WHITE);

    std::cout << "=== 対局終了 ===\n";
    std::cout << "黒: " << count_black << "個 / 白: " << count_white << "個\n";

    if (count_black > count_white) {
        std::cout << "黒の勝ちです！\n";
    } else if (count_white > count_black) {
        std::cout << "白の勝ちです！\n";
    } else {
        std::cout << "引き分けです！\n";
    }

    return 0;
}
