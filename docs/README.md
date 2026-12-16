# Prompt Room Native — ゲーム設計書一式

**Prompt Room Native — v0.4 / 2026-12-16**

チュートリアルは [調査ノート](00_research/05_tutorial.md) と [練習室の設計・受入試験](02_ux/05_tutorial.md) を参照。初回から通常の編集画面で始まり、右上の「練習」か F1 でのみ開く。

画風の差分は [UI仕様](02_ux/04_visual_styles.md) と [描画仕様](03_technical/05_visual_styles.md) を参照。v0.2各章には未実装の提案を含む。現行版の機能は [配布版の説明](../README.md) に記載。

## 本番の前提
**DirectX 12を使うWindows PC向けネイティブゲーム。スマートフォン・ブラウザゲームではない。**
既存Three.js/Docker版は機能を検証した原型（別系統）。ネイティブ版は同じ機能要求・データ概念を引き継ぐが、ブラウザ用UIや実行環境は引き継がない。
- ゲームの核: プロンプトから家具を生み、編集・配置・再生成し、複数の部屋を作品として保存。
- デモ: オリジナルの「月の工房」を使うvertical slice。描画・操作・ルール・保存・新室まで通し検証。
- 本番: 同じ機構にローカルQwenの導入、複数プロジェクト、部屋複製・コピー、ライブラリ、撮影・アクセシビリティ・配布を加える案。
- 版: v0.2、2026-12-16。v0.1の単一デモ仕様を拡張。記述は実装完了ではなく、ユーザー指定以外の詳細は提案・未決。
- 編集は正本ファイルへ。全文横断の要件は要求IDから追跡する。

## 読む順序
調査→GDD→ルール/シーン→UI/入力→技術→制作/QA→判断。実装担当は追跡表から入ってもよい。

| フォルダ | 文書 | 内容 |
|---|---|---|
| 00_research | [01_research_inventory.md](00_research/01_research_inventory.md) | 調査方法、GDDの100項目の棚卸し |
| | [02_game_ux_benchmark.md](00_research/02_game_ux_benchmark.md) | MakeRoom、Furnish Master、Sims 4、Unpacking、House Flipper 2、Tiny Gladeの比較 |
| | [03_sources.md](00_research/03_sources.md) | 資料索引・適用箇所 |
| | [04_visual_styles.md](00_research/04_visual_styles.md) | 画風切替の製品事例と公開GDD |
| | [05_tutorial.md](00_research/05_tutorial.md) | チュートリアルの先行事例・公開設計書・研究 |
| 01_game | [01_vision.md](01_game/01_vision.md) | GDD、体験、範囲、MDA |
| | [02_rules.md](01_game/02_rules.md) | 容量、配置、上限・失敗・小目標 |
| | [03_rooms.md](01_game/03_rooms.md) | シーン、初回、複数部屋、プロジェクト |
| 02_ux | [01_ui.md](02_ux/01_ui.md) | 画面構成、共通プロンプト、状態と文言 |
| | [02_input_accessibility.md](02_ux/02_input_accessibility.md) | PC操作、IME/DPI、アクセシビリティ |
| | [03_art_audio.md](02_ux/03_art_audio.md) | 画作り、音、撮影、アセット |
| | [04_visual_styles.md](02_ux/04_visual_styles.md) | 画風バーの位置、キー、比較、16種 |
| | [05_tutorial.md](02_ux/05_tutorial.md) | 任意の練習室、課題、保存と復帰、受入試験 |
| 03_technical | [01_engine.md](03_technical/01_engine.md) | D3D12、エンジン、性能 |
| | [02_ai.md](03_technical/02_ai.md) | Qwen、モデル管理・検証・導入 |
| | [03_data.md](03_technical/03_data.md) | アセット・配置分離、保存、履歴 |
| | [04_security_release.md](03_technical/04_security_release.md) | セキュリティ、ビルド・配布・サポート |
| | [05_visual_styles.md](03_technical/05_visual_styles.md) | 画風の描画、設定保存、受入条件 |
| 04_production | [01_roadmap.md](04_production/01_roadmap.md) | 制作工程、優先度、リスク |
| | [02_qa.md](04_production/02_qa.md) | 受入試験、性能、ユーザビリティ |
| | [03_decisions.md](04_production/03_decisions.md) | 明示要求と提案、未決、変更ログ |
| | [04_traceability.md](04_production/04_traceability.md) | 要求IDと仕様・受入テスト |

## 最優先の設計値（案）
| 部屋 | 内寸 | 家具 | 部品 |
|---|---:|---:|---:|
| S | 6×6m | 24 | 480 |
| M | 10×10m | 40 | 800 |
| L | 14×14m | 64 | 1280 |

プロジェクト最大12室案。家具1〜32部品。家具数と部品数の両方を制限し、家具上限でも上書き候補の差分が許容内なら編集可。部屋を新規作成できる。容量はDX12の上限ではなく、試作用のゲーム・技術予算。

## まず確認すべき5点
1. 選択時に実際の元プロンプトを共通「家具をつくる」欄へ反映し、別欄はつくらない。
2. 確定前プレビュー、旧家具保持、取消・Undo・再生成の扱い。
3. 容量到達後も続けられるUI、新室作成と別室保存。
4. デモ生成とQwenを明確に区別し、ローカルモデルの出力をデータとしてのみ扱う。
5. 描画・ゲームロジック・UI・推論・保存を分離し、まずWindows実機で成立性を検証する。

## 設計書の限界
競合作品は公開資料の確認であり、実プレイやUI実測は未実施。数値・PC仕様・モデル候補・本番アート量、商業条件は確定していない。実装状況とWindowsの検証結果はリポジトリのREADMEとActionsで追跡する。
