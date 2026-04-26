# Reversi Web — 開発ガイドライン

## スタック

- Next.js 16 App Router / TypeScript strict / Tailwind CSS 4
- 外部ゲームライブラリ禁止（bitboard・AI はすべて自前実装）

## ファイル責務

| ファイル | 責務 |
|----------|------|
| `lib/bitboard.ts` | BigInt ビットボード演算のみ。副作用なし。 |
| `lib/ai.ts` | アルファベータ探索のみ。UI 依存なし。 |
| `lib/game.ts` | UI 向けゲーム状態管理。bitboard のラッパー。 |
| `components/` | React コンポーネント。ロジックを持たない。 |

AI は `app/page.tsx` の `useEffect` から `setTimeout` で呼ぶ（UI スレッドで実行）。
Web Worker は使わない（このプロジェクトの Next.js 16 + Turbopack 環境でバンドルが安定しないため）。

## 新機能を追加する場合

1. `lib/game.ts` の `GameState` 型を拡張する
2. ロジックは `lib/` に、表示は `components/` に分離する
3. `workers/ai.worker.ts` は変更しない（AI の挙動変更は `lib/ai.ts` のみ）

## 禁止事項

- `any` 型の使用
- CSS Modules（Tailwind クラスのみ使用）
- 外部 UI コンポーネントライブラリの追加
- グラデーション多用・カード多重ネストなど AI 生成っぽい UI
- undo・難易度設定・サウンド等の未定義機能の追加

## ビルド・テスト

```bash
npx tsc --noEmit    # 型エラーなし確認
npm run build       # ビルドエラーなし確認
npm run dev         # localhost:3000 で動作確認
```
