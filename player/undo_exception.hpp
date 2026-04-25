#pragma once

#include <exception>

namespace reversi
{

// HumanPlayer が「matta」と入力したときにスローする例外。
// main.cpp のゲームループが捕捉して盤面を戻す。
class UndoRequestedException : public std::exception
{
public:
    const char* what() const noexcept override
    {
        return "Undo requested by human player";
    }
};

}  // namespace reversi
