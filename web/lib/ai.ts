// NOTE: my_ai_2.cpp の TypeScript 移植。BigInt で 64-bit ビットボード演算を実現。
import type { BitBoard } from './bitboard';
import {
  getLegalMoves, doMove, hasLegalMove, popcount, ctz, countEmpty,
} from './bitboard';

const SCORE_WIN  =  100000;
const SCORE_LOSE = -100000;
const SCORE_INF  =  200000;
const ENDGAME_DEPTH = 14;
const TIME_LIMIT_MS = 1800;
const MAX_DEPTH = 60;
// NOTE: TT サイズは 2^18 = 262144（メモリ節約のため C++ より小さい）
const TT_SIZE = 1 << 18;
const TT_MASK = TT_SIZE - 1;

const UINT64 = 0xffffffffffffffffn;

const TT_EXACT = 0;
const TT_LOWER = 1;
const TT_UPPER = 2;

interface TTEntry {
  hash: bigint;
  depth: number;
  score: number;
  flag: number;
  bestMove: number;
}

const POSITION_WEIGHTS: number[] = [
  100, -20,  10,   5,   5,  10, -20, 100,
  -20, -50,  -2,  -2,  -2,  -2, -50, -20,
   10,  -2,  -1,  -1,  -1,  -1,  -2,  10,
    5,  -2,  -1,  -1,  -1,  -1,  -2,   5,
    5,  -2,  -1,  -1,  -1,  -1,  -2,   5,
   10,  -2,  -1,  -1,  -1,  -1,  -2,  10,
  -20, -50,  -2,  -2,  -2,  -2, -50, -20,
  100, -20,  10,   5,   5,  10, -20, 100,
];

const CORNER_MASK = (1n << 0n) | (1n << 7n) | (1n << 56n) | (1n << 63n);

const CORNER_ADJ = [
  { corner: 1n << 0n,  danger: (1n << 1n) | (1n << 8n)  | (1n << 9n)  },
  { corner: 1n << 7n,  danger: (1n << 6n) | (1n << 15n) | (1n << 14n) },
  { corner: 1n << 56n, danger: (1n << 57n)| (1n << 48n) | (1n << 49n) },
  { corner: 1n << 63n, danger: (1n << 62n)| (1n << 55n) | (1n << 54n) },
];

// NOTE: Zobrist ハッシュ。C++ と同じ XOR-shift PRNG で初期化。
const ZOBRIST_BLACK: bigint[] = new Array(64);
const ZOBRIST_WHITE: bigint[] = new Array(64);
let ZOBRIST_SIDE: bigint;

(function initZobrist() {
  let seed = 0x12345678ABCDEF01n;
  const nextRand = (): bigint => {
    seed = (seed ^ ((seed << 13n) & UINT64)) & UINT64;
    seed = (seed ^ (seed >> 7n))  & UINT64;
    seed = (seed ^ ((seed << 17n) & UINT64)) & UINT64;
    return seed;
  };
  for (let i = 0; i < 64; i++) {
    ZOBRIST_BLACK[i] = nextRand();
    ZOBRIST_WHITE[i] = nextRand();
  }
  ZOBRIST_SIDE = nextRand();
})();

const tt: (TTEntry | null)[] = new Array(TT_SIZE).fill(null);

let deadline = 0;
let timeUp = false;

function movePriority(pos: number): number {
  const x = pos % 8, y = Math.floor(pos / 8);
  if ((x === 0 || x === 7) && (y === 0 || y === 7)) return 100;
  if ((x === 0 || x === 7) && (y === 1 || y === 6)) return -10;
  if ((x === 1 || x === 6) && (y === 0 || y === 7)) return -10;
  if ((x === 1 || x === 6) && (y === 1 || y === 6)) return -20;
  if (x === 0 || x === 7 || y === 0 || y === 7) return 10;
  return 0;
}

function sortMoves(moves: number[], bestMove: number): void {
  moves.sort((a, b) => {
    if (a === bestMove) return -1;
    if (b === bestMove) return 1;
    return movePriority(b) - movePriority(a);
  });
}

function computeHash(bb: BitBoard, isBlackTurn: boolean): bigint {
  let h = 0n;
  let tmp = bb.black;
  while (tmp !== 0n) { h ^= ZOBRIST_BLACK[ctz(tmp)]; tmp &= tmp - 1n; }
  tmp = bb.white;
  while (tmp !== 0n) { h ^= ZOBRIST_WHITE[ctz(tmp)]; tmp &= tmp - 1n; }
  if (isBlackTurn) h ^= ZOBRIST_SIDE;
  return h;
}

function countStableDisks(myBoard: bigint): number {
  let stable = 0n;
  for (let c = 0; c < 4; c++) {
    const { corner } = CORNER_ADJ[c];
    if ((myBoard & corner) === 0n) continue;
    stable |= corner;
    const cx = (c & 1) ? 7 : 0;
    const cy = (c & 2) ? 7 : 0;
    const dxH = (c & 1) ? -1 : 1;
    const dyV = (c & 2) ? -1 : 1;
    for (let x = cx + dxH; x >= 0 && x < 8; x += dxH) {
      const bit = 1n << BigInt(cy * 8 + x);
      if ((myBoard & bit) !== 0n) stable |= bit; else break;
    }
    for (let y = cy + dyV; y >= 0 && y < 8; y += dyV) {
      const bit = 1n << BigInt(y * 8 + cx);
      if ((myBoard & bit) !== 0n) stable |= bit; else break;
    }
  }
  return popcount(stable);
}

function evaluate(bb: BitBoard, myIsBlack: boolean): number {
  const myBoard  = myIsBlack ? bb.black : bb.white;
  const oppBoard = myIsBlack ? bb.white : bb.black;
  const empties  = countEmpty(bb);
  const isEndgame = empties <= 15;

  let score = 0;

  if (isEndgame) {
    score += 15 * (popcount(myBoard) - popcount(oppBoard));
  }

  let tmp = myBoard;
  while (tmp !== 0n) { const p = ctz(tmp); score += POSITION_WEIGHTS[p]; tmp &= tmp - 1n; }
  tmp = oppBoard;
  while (tmp !== 0n) { const p = ctz(tmp); score -= POSITION_WEIGHTS[p]; tmp &= tmp - 1n; }

  for (let i = 0; i < 4; i++) {
    const { corner, danger } = CORNER_ADJ[i];
    if ((myBoard & corner) !== 0n) {
      score += popcount(myBoard & danger) * 30;
    } else if ((oppBoard & corner) !== 0n) {
      score -= popcount(oppBoard & danger) * 30;
    }
  }

  const myMoves  = popcount(getLegalMoves(myBoard,  oppBoard));
  const oppMoves = popcount(getLegalMoves(oppBoard, myBoard));
  score += (isEndgame ? 5 : 15) * (myMoves - oppMoves);

  score += 20 * (countStableDisks(myBoard) - countStableDisks(oppBoard));
  score += 50 * (popcount(myBoard & CORNER_MASK) - popcount(oppBoard & CORNER_MASK));

  return score;
}

function legalList(legal: bigint): number[] {
  const result: number[] = [];
  let tmp = legal;
  while (tmp !== 0n) { result.push(ctz(tmp)); tmp &= tmp - 1n; }
  return result;
}

// NOTE: アルファベータ + 置換表
function alphaBeta(
  bb: BitBoard, depth: number, alpha: number, beta: number,
  isBlackTurn: boolean, myIsBlack: boolean
): number {
  if (performance.now() >= deadline) { timeUp = true; return 0; }

  const hash = computeHash(bb, isBlackTurn);
  const ttIdx = Number(hash & BigInt(TT_MASK));
  const tte = tt[ttIdx];
  let ttBestMove = -1;

  if (tte !== null && tte.hash === hash) {
    if (tte.depth >= depth) {
      if (tte.flag === TT_EXACT) return tte.score;
      if (tte.flag === TT_LOWER && tte.score > alpha) alpha = tte.score;
      if (tte.flag === TT_UPPER && tte.score < beta)  beta  = tte.score;
      if (alpha >= beta) return tte.score;
    }
    ttBestMove = tte.bestMove;
  }

  const legal = getLegalMoves(isBlackTurn ? bb.black : bb.white, isBlackTurn ? bb.white : bb.black);

  if (legal === 0n) {
    const oppLegal = getLegalMoves(isBlackTurn ? bb.white : bb.black, isBlackTurn ? bb.black : bb.white);
    if (oppLegal === 0n) {
      const myCnt  = myIsBlack ? popcount(bb.black) : popcount(bb.white);
      const oppCnt = myIsBlack ? popcount(bb.white) : popcount(bb.black);
      if (myCnt > oppCnt) return SCORE_WIN  + (myCnt - oppCnt);
      if (myCnt < oppCnt) return SCORE_LOSE - (oppCnt - myCnt);
      return 0;
    }
    return alphaBeta(bb, depth, alpha, beta, !isBlackTurn, myIsBlack);
  }

  if (depth === 0) return evaluate(bb, myIsBlack);

  const empties = countEmpty(bb);
  if (empties <= ENDGAME_DEPTH && depth >= empties) {
    return endgameSolve(bb, alpha, beta, isBlackTurn, myIsBlack);
  }

  const moveList = legalList(legal);
  sortMoves(moveList, ttBestMove);

  const isMyTurn = isBlackTurn === myIsBlack;
  const origAlpha = alpha;
  let bestScore = isMyTurn ? -SCORE_INF : SCORE_INF;
  let bestMove  = moveList[0];

  for (const pos of moveList) {
    if (timeUp) return bestScore;
    const next = doMove(pos, bb, isBlackTurn);
    const val  = alphaBeta(next, depth - 1, alpha, beta, !isBlackTurn, myIsBlack);
    if (isMyTurn) {
      if (val > bestScore) { bestScore = val; bestMove = pos; }
      if (bestScore > alpha) alpha = bestScore;
    } else {
      if (val < bestScore) { bestScore = val; bestMove = pos; }
      if (bestScore < beta) beta = bestScore;
    }
    if (alpha >= beta) break;
  }

  if (!timeUp) {
    let flag: number;
    if (isMyTurn) {
      flag = bestScore <= origAlpha ? TT_UPPER : bestScore >= beta ? TT_LOWER : TT_EXACT;
    } else {
      flag = bestScore >= beta ? TT_LOWER : bestScore <= origAlpha ? TT_UPPER : TT_EXACT;
    }
    tt[ttIdx] = { hash, depth, score: bestScore, flag, bestMove };
  }

  return bestScore;
}

// NOTE: 終盤完全読み（残り空きマス ≤ ENDGAME_DEPTH のとき使用）
function endgameSolve(
  bb: BitBoard, alpha: number, beta: number,
  isBlackTurn: boolean, myIsBlack: boolean
): number {
  if (performance.now() >= deadline) { timeUp = true; return 0; }

  const legal = getLegalMoves(isBlackTurn ? bb.black : bb.white, isBlackTurn ? bb.white : bb.black);

  if (legal === 0n) {
    const oppLegal = getLegalMoves(isBlackTurn ? bb.white : bb.black, isBlackTurn ? bb.black : bb.white);
    if (oppLegal === 0n) {
      const myCnt  = myIsBlack ? popcount(bb.black) : popcount(bb.white);
      const oppCnt = myIsBlack ? popcount(bb.white) : popcount(bb.black);
      if (myCnt > oppCnt) return SCORE_WIN  + (myCnt - oppCnt);
      if (myCnt < oppCnt) return SCORE_LOSE - (oppCnt - myCnt);
      return 0;
    }
    return endgameSolve(bb, alpha, beta, !isBlackTurn, myIsBlack);
  }

  const hash   = computeHash(bb, isBlackTurn);
  const ttIdx  = Number(hash & BigInt(TT_MASK));
  const ttBest = (tt[ttIdx]?.hash === hash) ? (tt[ttIdx]!.bestMove) : -1;

  const moveList = legalList(legal);
  sortMoves(moveList, ttBest);

  const isMyTurn = isBlackTurn === myIsBlack;
  const origAlpha = alpha;
  let bestScore = isMyTurn ? -SCORE_INF : SCORE_INF;
  let bestMove  = moveList[0];

  for (const pos of moveList) {
    if (timeUp) return bestScore;
    const next = doMove(pos, bb, isBlackTurn);
    const val  = endgameSolve(next, alpha, beta, !isBlackTurn, myIsBlack);
    if (isMyTurn) {
      if (val > bestScore) { bestScore = val; bestMove = pos; }
      if (bestScore > alpha) alpha = bestScore;
    } else {
      if (val < bestScore) { bestScore = val; bestMove = pos; }
      if (bestScore < beta) beta = bestScore;
    }
    if (alpha >= beta) break;
  }

  if (!timeUp) {
    let flag: number;
    if (isMyTurn) {
      flag = bestScore <= origAlpha ? TT_UPPER : bestScore >= beta ? TT_LOWER : TT_EXACT;
    } else {
      flag = bestScore >= beta ? TT_LOWER : bestScore <= origAlpha ? TT_UPPER : TT_EXACT;
    }
    tt[ttIdx] = { hash, depth: 64, score: bestScore, flag, bestMove };
  }

  return bestScore;
}

// NOTE: 反復深化。時間切れまで depth を増やして最善手を更新し続ける。
export function findBestMove(
  bb: BitBoard, myIsBlack: boolean, timeLimitMs: number = TIME_LIMIT_MS
): number {
  deadline = performance.now() + timeLimitMs;
  timeUp   = false;

  const player   = myIsBlack ? bb.black : bb.white;
  const opponent = myIsBlack ? bb.white : bb.black;
  const moveList = legalList(getLegalMoves(player, opponent));
  if (moveList.length === 0) return -1;
  if (moveList.length === 1) return moveList[0];

  sortMoves(moveList, -1);
  let bestPos = moveList[0];

  for (let depth = 1; depth <= MAX_DEPTH; depth++) {
    timeUp = false;
    let depthBestPos   = moveList[0];
    let depthBestScore = -SCORE_INF;

    for (const pos of moveList) {
      if (timeUp) break;
      const next  = doMove(pos, bb, myIsBlack);
      const score = alphaBeta(next, depth - 1, -SCORE_INF, SCORE_INF, !myIsBlack, myIsBlack);
      if (!timeUp && score > depthBestScore) {
        depthBestScore = score;
        depthBestPos   = pos;
      }
    }

    if (timeUp) break;
    bestPos = depthBestPos;
    sortMoves(moveList, bestPos);
  }

  return bestPos;
}

export function hasAnyLegalMove(bb: BitBoard, isBlack: boolean): boolean {
  const p = isBlack ? bb.black : bb.white;
  const o = isBlack ? bb.white : bb.black;
  return getLegalMoves(p, o) !== 0n;
}
