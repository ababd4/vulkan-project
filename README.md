# ThirdEngine

C++20 と Vulkan 1.3 で作成している個人用3Dレンダリングエンジン

## 主な機能
- gltfファイル読み込み・描画機能
- PBR, Phongシェーディング対応

## アーキテクチャ
1. `AssetLoader`: `.glb` 等をパースし CPU 側の `ModelAsset` を構築
2. `ResourceManager`: GPU バッファ・テクスチャ・マテリアルを生成しハンドルを返却
3. `Scene`: エンティティの親子関係と `TransformComponent` から `worldTransform` を計算
4. `RenderSystem`: `Scene` と `ResourceManager` から描画に必要な `RenderData` を抽出
5. `Renderer`: `ShadowPass` -> `MainPass` -> `DebugOverlayPass` の順でコマンドを発行

## ブランチ運用ルール

`main` ブランチは常にビルド・実行できる状態を維持し、作業ごとに短い寿命のブランチを切って開発する。

### ブランチ命名規則
- `feat/<name>` : 新機能の追加（例: `feat/draw-sorting`, `feat/scene-lights`）
- `refactor/<name>` : 機能を変えないコード整理・構造改善（例: `refactor/remove-old-code`）
- `fix/<name>` : バグ修正（例: `fix/shadow-bias`）
- `exp/<name>` : 実験・プロトタイプ実装（採用しない場合はブランチごと破棄）
- `chore/<name>` : ビルド設定、ドキュメント、リポジトリ管理（例: `chore/update-gitignore`）

### 統合・共有の基本方針
- **`main` を唯一のハブにする**: 作業ブランチ同士（`feat/A` と `feat/B` など）は直接マージしない。
```bash
  git checkout main
  git merge --squash feat/<name>
  git commit -m "feat: <summary>"
  git branch -D feat/<name>