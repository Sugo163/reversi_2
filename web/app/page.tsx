'use client';

import { useCallback, useEffect, useRef, useState } from 'react';
import type { GameState } from '@/lib/game';
import { newGame, applyMoveToState } from '@/lib/game';
import Board from '@/components/Board';
import ResultModal from '@/components/ResultModal';

export default function Home() {
  const [state, setState] = useState<GameState | null>(null);
  const workerRef = useRef<Worker | null>(null);

  // Web Worker を一度だけ作成
  useEffect(() => {
    workerRef.current = new Worker(
      new URL('../workers/ai.worker.ts', import.meta.url)
    );
    workerRef.current.onmessage = (e: MessageEvent<{ move: number }>) => {
      setState(prev => {
        if (!prev || prev.phase !== 'ai-thinking') return prev;
        const { move } = e.data;
        if (move < 0) return { ...prev, phase: 'playing' };
        return applyMoveToState(prev, move);
      });
    };
    return () => { workerRef.current?.terminate(); };
  }, []);

  // AI の手番になったら Worker に計算を依頼
  useEffect(() => {
    if (!state || state.phase !== 'ai-thinking') return;
    workerRef.current?.postMessage({
      bb: { black: state.bb.black, white: state.bb.white },
      myIsBlack: !state.playerIsBlack,
    });
  }, [state]);

  const handleSelectColor = useCallback((playerIsBlack: boolean) => {
    setState(newGame(playerIsBlack));
  }, []);

  const handleMove = useCallback((pos: number) => {
    setState(prev => {
      if (!prev || prev.phase !== 'playing') return prev;
      return applyMoveToState(prev, pos);
    });
  }, []);

  const handleRestart = useCallback(() => {
    setState(null);
  }, []);

  // 選択画面
  if (!state || state.phase === 'selecting') {
    return (
      <main className="min-h-screen flex flex-col items-center justify-center bg-stone-100 gap-8 px-4">
        <h1 className="text-2xl font-bold font-mono text-stone-800 tracking-tight">
          Reversi
        </h1>
        <p className="text-stone-500 font-mono text-sm">先攻・後攻を選んでください</p>
        <div className="flex gap-4">
          <button
            onClick={() => handleSelectColor(true)}
            className="flex flex-col items-center gap-2 px-8 py-5 border-2 border-stone-800 rounded hover:bg-stone-800 hover:text-white transition-colors group"
          >
            <span className="w-10 h-10 rounded-full bg-zinc-900 group-hover:bg-white transition-colors shadow" />
            <span className="font-mono text-sm font-semibold">黒（先攻）</span>
          </button>
          <button
            onClick={() => handleSelectColor(false)}
            className="flex flex-col items-center gap-2 px-8 py-5 border-2 border-stone-800 rounded hover:bg-stone-800 hover:text-white transition-colors group"
          >
            <span className="w-10 h-10 rounded-full bg-white border-2 border-stone-400 group-hover:border-white transition-colors shadow" />
            <span className="font-mono text-sm font-semibold">白（後攻）</span>
          </button>
        </div>
      </main>
    );
  }

  const isPlayerTurn = state.phase === 'playing';
  const isThinking   = state.phase === 'ai-thinking';

  return (
    <main className="min-h-screen flex flex-col items-center justify-center bg-stone-100 py-8 px-4">
      <h1 className="text-lg font-bold font-mono text-stone-700 mb-6 tracking-tight">
        Reversi
      </h1>
      <Board
        bb={state.bb}
        legalMoves={state.legalMoves}
        isPlayerTurn={isPlayerTurn}
        onMove={handleMove}
        blackCount={state.blackCount}
        whiteCount={state.whiteCount}
        isThinking={isThinking}
        playerIsBlack={state.playerIsBlack}
      />
      {state.phase === 'game-over' && (
        <ResultModal
          winner={state.winner}
          blackCount={state.blackCount}
          whiteCount={state.whiteCount}
          playerIsBlack={state.playerIsBlack}
          onRestart={handleRestart}
        />
      )}
    </main>
  );
}
