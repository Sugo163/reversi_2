'use client';

import type { BitBoard } from '@/lib/bitboard';
import Cell from './Cell';

interface Props {
  bb: BitBoard;
  legalMoves: number[];
  isPlayerTurn: boolean;
  onMove: (pos: number) => void;
  blackCount: number;
  whiteCount: number;
  isThinking: boolean;
  playerIsBlack: boolean;
}

export default function Board({
  bb, legalMoves, isPlayerTurn, onMove,
  blackCount, whiteCount, isThinking, playerIsBlack,
}: Props) {
  const legalSet = new Set(legalMoves);

  function cellState(pos: number): 'empty' | 'black' | 'white' {
    const bit = 1n << BigInt(pos);
    if ((bb.black & bit) !== 0n) return 'black';
    if ((bb.white & bit) !== 0n) return 'white';
    return 'empty';
  }

  return (
    <div className="flex flex-col items-center gap-4">
      {/* スコア行 */}
      <div className="flex items-center gap-6 font-mono text-sm text-stone-600">
        <span className="flex items-center gap-1.5">
          <span className="inline-block w-4 h-4 rounded-full bg-zinc-900 shadow" />
          黒 {blackCount}
        </span>
        <span className="flex items-center gap-1.5">
          <span className="inline-block w-4 h-4 rounded-full bg-white border border-stone-300 shadow" />
          白 {whiteCount}
        </span>
        <span className="text-stone-400 text-xs">
          {isThinking ? '思考中...' : isPlayerTurn ? 'あなたの番' : ''}
        </span>
      </div>

      {/* ボード */}
      <div
        className="grid border-2 border-[#0d2818]"
        style={{
          gridTemplateColumns: 'repeat(8, 1fr)',
          backgroundColor: '#0d2818',
          gap: '2px',
          padding: '2px',
        }}
      >
        {Array.from({ length: 64 }, (_, pos) => {
          const state = cellState(pos);
          const isLegal = isPlayerTurn && legalSet.has(pos);
          return (
            <div
              key={pos}
              className="w-10 h-10 sm:w-12 sm:h-12"
              style={{ backgroundColor: '#2d6a4f' }}
            >
              <Cell
                state={state}
                isLegal={isLegal}
                onClick={() => { if (isLegal) onMove(pos); }}
              />
            </div>
          );
        })}
      </div>

      {/* 対戦情報 */}
      <p className="text-xs text-stone-400 font-mono">
        あなた: {playerIsBlack ? '黒' : '白'} / AI: {playerIsBlack ? '白' : '黒'}
      </p>
    </div>
  );
}
