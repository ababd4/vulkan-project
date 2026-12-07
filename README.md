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