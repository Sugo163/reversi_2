/// <reference lib="webworker" />

import { findBestMove } from '../lib/ai';
import type { BitBoard } from '../lib/bitboard';

interface WorkerRequest {
  bb: BitBoard;
  myIsBlack: boolean;
}

interface WorkerResponse {
  move: number;
}

self.onmessage = (e: MessageEvent<WorkerRequest>) => {
  const { bb, myIsBlack } = e.data;
  const move = findBestMove(bb, myIsBlack);
  self.postMessage({ move } satisfies WorkerResponse);
};

export {};
