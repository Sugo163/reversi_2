# AI Logic Rules

- `lib/bitboard.ts` の関数はすべて純粋関数（副作用なし・引数を変更しない）
- BigInt リテラルは必ず `n` suffix: `1n`, `0xfen`
- 時間計測は `performance.now()`（`Date.now()` 禁止）
- 置換表のサイズ上限: 2^18 エントリ（メモリ節約）
- 探索深さ上限: 60（スタックオーバーフロー防止）
- 時間制限: 1800ms（BigInt 演算コスト考慮）
