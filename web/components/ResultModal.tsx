'use client';

import type { Winner } from '@/lib/game';

interface Props {
  winner: Winner;
  blackCount: number;
  whiteCount: number;
  playerIsBlack: boolean;
  onRestart: () => void;
}

export default function ResultModal({
  winner, blackCount, whiteCount, playerIsBlack, onRestart,
}: Props) {
  const playerWon =
    (winner === 'black' && playerIsBlack) ||
    (winner === 'white' && !playerIsBlack);
  const isDraw = winner === 'draw';

  const headline = isDraw ? '引き分け' : playerWon ? '勝ち' : '負け';

  return (
    <div className="fixed inset-0 flex items-center justify-center bg-black/50">
      <div className="bg-white rounded-lg p-8 flex flex-col items-center gap-5 shadow-xl min-w-[220px]">
        <h2 className="text-2xl font-bold tracking-tight text-stone-800">{headline}</h2>
        <div className="flex gap-6 font-mono text-stone-600 text-sm">
          <span>黒 {blackCount}</span>
          <span>白 {whiteCount}</span>
        </div>
        <button
          onClick={onRestart}
          className="mt-2 px-6 py-2 bg-stone-800 text-white rounded font-mono text-sm hover:bg-stone-700 transition-colors"
        >
          もう一度
        </button>
      </div>
    </div>
  );
}
