# ネイティブエンジン・Direct3D 12（TDD）

**Prompt Room Native — v0.2 / 2026-12-16 / 設計提案（未実装）**

[設計書トップ](../README.md)

## 推奨基盤

| 項目 | 採用案 | 説明 |
|---|---|---|
| 言語 | C++20 | RAII、データ構造、型安全性 |
| ビルド | CMake + Visual Studio 2022以降の適切なツールセット | バージョン固定、Debug/Release |
| ウィンドウ／入力 | Win32、Raw Inputは必要に応じ採用 | キーボード・マウス・IME／DPI対応 |
| 描画 | D3D12 + DXGI + HLSL (DXC) | ラップしすぎず、描画資源とゲームロジックを分離 |
| 数学 | DirectXMath | カメラ、行列、レイ、境界判定 |
| UI | 独自レイアウトの2D UI + DirectWrite（日本語・IME対応） | 初期プロトタイプにはDear ImGui等も候補。ただし完成ゲームのUIとは分ける |
| AI | ローカル推論バックエンドをインターフェースで分離 | D3D12の描画キューにAIを同期的に詰め込まない |
| 保存 | JSON + PNGサムネイル | 汎用で検査可能 |

公式D3D12サンプルにはD3D11On12を使いDirect2D UIをD3D12描画に重ねる構成もある。[R12] これを選ぶ場合はバックバッファのAcquire/Release、状態遷移、Flushを適切に管理し、D3D12描画だけで完結する2D UI案と比較する。日本語UIとIME入力の検証を早期に行う。

## モジュール境界

```text
app/
  WinMain / Window / Input / AppState
engine/
  d3d12/     Device, SwapChain, FrameContext, DescriptorAllocator,
             ResourceStateTracker, PipelineCache, MeshCache
  renderer/  Camera, SceneRenderer, ShadowPass, Picking, UIComposite
game/
  project/   Project, Room, Asset, Instance, RoomManager
  editor/    Selection, Gizmo, PlacementValidator, EditCommands, History
  ui/        RoomBrowser, PromptPanel, Inspector, CapacityBar, Dialogs
ai/
  IGenerator, DemoGenerator, LocalQwenGenerator, ModelInstaller, Worker
io/
  SaveStore, Migration, ImportExport, Screenshot
shaders/
  PBRLite.hlsl, Shadow.hlsl, Outline.hlsl, UI.hlsl
tests/
  unit/, integration/, render_goldens/, performance/
```

ゲームのルールはD3D12デバイスや実AIに依存させない。PlacementValidatorや容量計算はヘッドレスな単体テストにできる。

## D3D12初期化とフレーム資源

- DXGIアダプター列挙、対応D3D12デバイス（初期目安Feature Level 12_0）、必要機能・専用メモリの取得。実際の対象機種は後から測定し確定する。
- DXGI flip-model swap chain（`DXGI_SWAP_EFFECT_FLIP_DISCARD`）、2〜3 back buffer、ウィンドウサイズ変更時のフェンス待機とRTV/DSV再作成。MSAAを使用する場合は別RTから解決する。[R9]
- 1 Graphics Queue + frame ring。最初から複数キューを強制せず、資源アップロードは初期化または明確な同期点で実行。最適化段階にCopy Queueを追加。
- フレームごとのcommand allocator、command list、fence value、upload ring、dynamic descriptors。GPU実行完了前にallocatorやGPU参照中の領域を再利用しない。
- RTV/DSV、CBV/SRV/UAV、sampler descriptorを管理。Root SignatureとPSOを固定バリエーションに限定し、動的リソース割当を小さくする。[R10][R11]
- 状態遷移を追跡し、RenderTarget/DepthWrite/ShaderResource/Presentを正しく切り替える。GPUとCPUの同期はfenceで制御し、毎フレームのglobal waitを避ける。[R13]
- 背景部屋への切替では旧インスタンスをCPUから取り除き、GPU参照終了まではdeferred release queueに保持する。

## 描画パス（MVP）

```text
Scene update / Pick request
        ↓
Shadow depth (directional light)
        ↓
Opaque floor / walls / furniture (instanced)
        ↓
Selected object outline / placement ghost / grid / gizmo
        ↓
Tone map・SDR出力
        ↓
UI compositing
        ↓
Present + Fence
```

- 初期はForward rendering + ライト1〜数灯のシンプルなPBR風マテリアル。レイトレーシング、GI、複雑なポストエフェクトは非必須。
- ユニット形状のVertex/Index Bufferは共有する。家具インスタンスID→各部品のワールド行列、色、ラフネス、発光フラグをインスタンスバッファへ展開。形状×材質系統でまとめてDrawIndexedInstancedを行う。
- 最大1,280部品のL室で、各部品を個別のmesh生成・個別のGPUリソース割当にしない。CPU側の家具単位とGPU側の部品単位を分離。
- 透明ゴーストは別PSOで描画。衝突状態を色・輪郭・メッセージで表示する。床グリッドはシェーダーで描画し、線オブジェクトの大量生成を避ける。
- 選択はCPUのスクリーン座標からレイ生成→AABB/OBB絞込→パーツ形状テストを基本とする。GPU IDバッファのピッキングは後から精度・性能を比較。同期読み戻しで入力を止めない。
- GPU IDバッファを使う場合、整数IDを描画し、readbackをringに分ける。遅延結果にはフレーム番号とカメラ状態を持たせ、部屋切替後の古い選択結果を破棄。
- 色変換、逆転置法線、プリミティブの接地・寸法、画面座標DPI補正をテストする。

## 初期性能目標（測定値ではない）

| 指標 | 初期目標 |
|---|---|
| 解像度 | 1920×1080を標準（1280×720、2560×1440も検証） |
| 描画 | 60 fps目標：16.7ms/frame、低品質設定で30 fpsを下限目標 |
| 最大アクティブ負荷 | L室64家具・1,280部品。過負荷時も既存家具を自動削除しない |
| 操作応答 | 選択・ドラッグは通常1〜2フレーム以内を目標 |
| 部屋切替 | 既に保存済みの小〜中サイズで1秒以内を目標。遅い場合にローディング表示 |
| AI推論 | 非同期。時間目標はモデル・CPU/GPU/RAM構成を決めてから測定 |
| メモリ | 描画用とモデル用を別計測。予算超過時はモデル停止／画質低減を案内 |

負荷試験はGPU名、CPU、RAM、VRAM、OS、ドライバー、解像度、画質、部品数を記録し、平均fpsだけでなくp95フレーム時間、CPU/GPU時間、最大メモリ、推論中のフレーム時間を測定する。WARPは起動・描画スモークテストに利用可能な候補だが実GPU性能の代替としない。

## 本番プラットフォームの境界
Windowsの実行ファイルであることを受入条件とする。Three.js、Vite、Node.js、ブラウザ、WebView、ローカルHTTPサーバーは実行時必須にしない。既存Dockerは旧Webデモ用。LinuxコンテナではWindows上のD3D12実GPU・IME・ウィンドウ制御の受入試験を代替できない。
- 開発はWindows SDK、CMake、MSVC、DXCバージョンをロックし、Debug/RelWithDebInfo/Releaseをビルド。CIの単体テストと本番GPU試験を分ける。
- 最低対応OS版、GPU feature level、shader model、ドライバはハードウェア調査で固定。対応なし時は理由を表示して安全に終了。

## データ・スレッド所有権
- UI/main thread: アプリ状態、コマンド確定、入力、プロジェクトの書き込み所有者。
- render: 初期はmainと同一スレッド。GPU資源寿命をフェンスまで維持。
- inference worker: 不変ジョブ入力と候補出力のみ。Projectを直接変更しない。
- I/O worker: 不変スナップショットに対し保存。保存完了と世代番号をUIへ返す。書き込み競合は直列化。
- 同時生成1件。スレッド終了タイムアウト、AIキャンセルの遅延、古いジョブ破棄を試験。
- メモリ監視ではCPU RAM、VRAM使用量、GPU budget、モデル読み込み、履歴、サムネイルを別記録。測定前に最低動作RAM/VRAMを断定しない。

## レンダリング品質段階案
| 設定 | 影 | AA | 画質の変更範囲 |
|---|---|---|---|
| 低 | 低解像度または簡易影 | 選択式 | 光エフェクトを縮小、部屋の全家具を描画 |
| 標準 | 方向光のシャドウマップ | 選択式 | 既定の色・発光・輪郭 |
| 高（要測定） | 高解像度 | 選択式 | 影品質等を増強。容量ルールは不変 |

## 実装上の失敗・復旧
D3D12 debug layer/GBVは小シーン検証、PIXなどでパフォーマンス計測、DREDでdevice removed診断（[R19][R20]）。GPUデバイス喪失時は保存できる状態を退避し、デバイス再作成成功時のみ再開。無限リトライしない。
