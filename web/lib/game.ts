import type { BitBoard } from './bitboard';
import {
  initBitBoard, doMove, legalMoveList, hasLegalMove,
  countBlack, countWhite, isGameOver,
} from './bitboard';

export type Phase = 'selecting' | 'playing' | 'ai-thinking' | 'game-over';
export type Winner = 'black' | 'white' | 'draw' | null;

export interface GameState {
  readonly bb: BitBoard;
  readonly isBlackTurn: boolean;
  readonly phase: Phase;
  readonly playerIsBlack: boolean;
  readonly winner: Winner;
  readonly legalMoves: number[];
  readonly blackCount: number;
  readonly whiteCount: number;
}

export function newGame(playerIsBlack: boolean): GameState {
  const bb = initBitBoard();
  const isBlackTurn = true;
  const legalMoves = legalMoveList(bb.black, bb.white);
  const phase: Phase = playerIsBlack ? 'playing' : 'ai-thinking';
  return {
    bb, isBlackTurn, phase, playerIsBlack,
    winner: null, legalMoves,
    blackCount: countBlack(bb), whiteCount: countWhite(bb),
  };
}

// NOTE: 着手後のゲーム状態を計算。パスを自動処理する。
export function applyMoveToState(state: GameState, pos: number): GameState {
  const newBb = doMove(pos, state.bb, state.isBlackTurn);
  return advanceTurn({ ...state, bb: newBb }, !state.isBlackTurn);
}

function advanceTurn(state: GameState, nextIsBlack: boolean): GameState {
  const bb = state.bb;

  if (isGameOver(bb)) {
    return buildGameOver(state);
  }

  const nextPlayer   = nextIsBlack ? bb.black : bb.white;
  const nextOpponent = nextIsBlack ? bb.white : bb.black;

  if (hasLegalMove(nextPlayer, nextOpponent)) {
    const legalMoves = legalMoveList(nextPlayer, nextOpponent);
    const isPlayerTurn = nextIsBlack === state.playerIsBlack;
    const phase: Phase = isPlayerTurn ? 'playing' : 'ai-thinking';
    return {
      ...state,
      isBlackTurn: nextIsBlack,
      phase, legalMoves,
      blackCount: countBlack(bb), whiteCount: countWhite(bb),
    };
  }

  // パス: 相手に手番が戻るか、両者パスでゲーム終了
  const prevPlayer   = nextIsBlack ? bb.white : bb.black;
  const prevOpponent = nextIsBlack ? bb.black : bb.white;
  if (!hasLegalMove(prevPlayer, prevOpponent)) {
    return buildGameOver(state);
  }

  // 相手の手番に戻す（パス）
  return advanceTurn({ ...state, bb }, !nextIsBlack);
}

function buildGameOver(state: GameState): GameState {
  const b = countBlack(state.bb);
  const w = countWhite(state.bb);
  const winner: Winner = b > w ? 'black' : w > b ? 'white' : 'draw';
  return {
    ...state,
    phase: 'game-over',
    winner,
    legalMoves: [],
    blackCount: b, whiteCount: w,
  };
}
