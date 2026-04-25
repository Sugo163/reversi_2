// NOTE: uint64_t を BigInt で代替。全関数は純粋関数（副作用なし）

type BB = bigint;

const NOT_A_FILE: BB = 0xfefefefefefefefen; // A列(x=0)を0クリア
const NOT_H_FILE: BB = 0x7f7f7f7f7f7f7f7fn; // H列(x=7)を0クリア
const FULL_BOARD: BB = 0xffffffffffffffffn;

export interface BitBoard {
  readonly black: BB;
  readonly white: BB;
}

export function initBitBoard(): BitBoard {
  return {
    // e4(28), d5(35) = 黒; d4(27), e5(36) = 白
    black: (1n << 28n) | (1n << 35n),
    white: (1n << 27n) | (1n << 36n),
  };
}

// NOTE: 各方向に相手石を塗り広げて空きマスに到達したら合法手とする
export function getLegalMoves(player: BB, opponent: BB): BB {
  const empty = ~(player | opponent) & FULL_BOARD;
  let moves = 0n;
  let masked: BB;
  let f: BB;

  // 右(+x): <<1
  masked = opponent & NOT_H_FILE;
  f  = masked & ((player & NOT_H_FILE) << 1n);
  f |= masked & (f << 1n); f |= masked & (f << 1n);
  f |= masked & (f << 1n); f |= masked & (f << 1n);
  f |= masked & (f << 1n);
  moves |= empty & (f << 1n);

  // 左(-x): >>1
  masked = opponent & NOT_A_FILE;
  f  = masked & ((player & NOT_A_FILE) >> 1n);
  f |= masked & (f >> 1n); f |= masked & (f >> 1n);
  f |= masked & (f >> 1n); f |= masked & (f >> 1n);
  f |= masked & (f >> 1n);
  moves |= empty & (f >> 1n);

  // 下(+y): <<8
  f  = opponent & (player << 8n);
  f |= opponent & (f << 8n); f |= opponent & (f << 8n);
  f |= opponent & (f << 8n); f |= opponent & (f << 8n);
  f |= opponent & (f << 8n);
  moves |= empty & (f << 8n);

  // 上(-y): >>8
  f  = opponent & (player >> 8n);
  f |= opponent & (f >> 8n); f |= opponent & (f >> 8n);
  f |= opponent & (f >> 8n); f |= opponent & (f >> 8n);
  f |= opponent & (f >> 8n);
  moves |= empty & (f >> 8n);

  // 右下(+x,+y): <<9
  masked = opponent & NOT_H_FILE;
  f  = masked & ((player & NOT_H_FILE) << 9n);
  f |= masked & (f << 9n); f |= masked & (f << 9n);
  f |= masked & (f << 9n); f |= masked & (f << 9n);
  f |= masked & (f << 9n);
  moves |= empty & (f << 9n);

  // 左下(-x,+y): <<7
  masked = opponent & NOT_A_FILE;
  f  = masked & ((player & NOT_A_FILE) << 7n);
  f |= masked & (f << 7n); f |= masked & (f << 7n);
  f |= masked & (f << 7n); f |= masked & (f << 7n);
  f |= masked & (f << 7n);
  moves |= empty & (f << 7n);

  // 右上(+x,-y): >>7
  masked = opponent & NOT_H_FILE;
  f  = masked & ((player & NOT_H_FILE) >> 7n);
  f |= masked & (f >> 7n); f |= masked & (f >> 7n);
  f |= masked & (f >> 7n); f |= masked & (f >> 7n);
  f |= masked & (f >> 7n);
  moves |= empty & (f >> 7n);

  // 左上(-x,-y): >>9
  masked = opponent & NOT_A_FILE;
  f  = masked & ((player & NOT_A_FILE) >> 9n);
  f |= masked & (f >> 9n); f |= masked & (f >> 9n);
  f |= masked & (f >> 9n); f |= masked & (f >> 9n);
  f |= masked & (f >> 9n);
  moves |= empty & (f >> 9n);

  return moves;
}

// NOTE: 各方向に走査して挟まれた相手石を返す
export function getFlips(pos: number, player: BB, opponent: BB): BB {
  const disk = 1n << BigInt(pos);
  if ((disk & (player | opponent)) !== 0n) return 0n;

  let flipped = 0n;
  let temp: BB;
  let t: BB;

  temp = 0n; t = (disk & NOT_H_FILE) << 1n;
  while ((t & opponent) !== 0n) { temp |= t; t = (t & NOT_H_FILE) << 1n; }
  if ((t & player) !== 0n) flipped |= temp;

  temp = 0n; t = (disk & NOT_A_FILE) >> 1n;
  while ((t & opponent) !== 0n) { temp |= t; t = (t & NOT_A_FILE) >> 1n; }
  if ((t & player) !== 0n) flipped |= temp;

  temp = 0n; t = disk << 8n;
  while ((t & opponent) !== 0n) { temp |= t; t <<= 8n; }
  if ((t & player) !== 0n) flipped |= temp;

  temp = 0n; t = disk >> 8n;
  while ((t & opponent) !== 0n) { temp |= t; t >>= 8n; }
  if ((t & player) !== 0n) flipped |= temp;

  temp = 0n; t = (disk & NOT_H_FILE) << 9n;
  while ((t & opponent) !== 0n) { temp |= t; t = (t & NOT_H_FILE) << 9n; }
  if ((t & player) !== 0n) flipped |= temp;

  temp = 0n; t = (disk & NOT_A_FILE) << 7n;
  while ((t & opponent) !== 0n) { temp |= t; t = (t & NOT_A_FILE) << 7n; }
  if ((t & player) !== 0n) flipped |= temp;

  temp = 0n; t = (disk & NOT_H_FILE) >> 7n;
  while ((t & opponent) !== 0n) { temp |= t; t = (t & NOT_H_FILE) >> 7n; }
  if ((t & player) !== 0n) flipped |= temp;

  temp = 0n; t = (disk & NOT_A_FILE) >> 9n;
  while ((t & opponent) !== 0n) { temp |= t; t = (t & NOT_A_FILE) >> 9n; }
  if ((t & player) !== 0n) flipped |= temp;

  return flipped;
}

export function doMove(pos: number, bb: BitBoard, isBlack: boolean): BitBoard {
  const player = isBlack ? bb.black : bb.white;
  const opponent = isBlack ? bb.white : bb.black;
  const disk = 1n << BigInt(pos);
  const flipped = getFlips(pos, player, opponent);
  if (flipped === 0n) return bb;

  const newPlayer = player | disk | flipped;
  const newOpponent = opponent & ~flipped;
  return isBlack
    ? { black: newPlayer, white: newOpponent }
    : { black: newOpponent, white: newPlayer };
}

export function popcount(x: BB): number {
  let n = 0;
  let v = x;
  while (v !== 0n) { v &= v - 1n; n++; }
  return n;
}

export function ctz(x: BB): number {
  if (x === 0n) return 64;
  let n = 0;
  let v = x;
  while ((v & 1n) === 0n) { v >>= 1n; n++; }
  return n;
}

export function legalMoveList(player: BB, opponent: BB): number[] {
  let moves = getLegalMoves(player, opponent);
  const result: number[] = [];
  while (moves !== 0n) {
    result.push(ctz(moves));
    moves &= moves - 1n;
  }
  return result;
}

export function hasLegalMove(player: BB, opponent: BB): boolean {
  return getLegalMoves(player, opponent) !== 0n;
}

export function isGameOver(bb: BitBoard): boolean {
  return (
    !hasLegalMove(bb.black, bb.white) &&
    !hasLegalMove(bb.white, bb.black)
  );
}

export function countBlack(bb: BitBoard): number {
  return popcount(bb.black);
}

export function countWhite(bb: BitBoard): number {
  return popcount(bb.white);
}

export function countEmpty(bb: BitBoard): number {
  return 64 - popcount(bb.black | bb.white);
}
