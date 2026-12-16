# 要求トレーサビリティ（実装・テストの対応表）

**Prompt Room Native — v0.2 / 2026-12-16 / 設計提案（未実装）**

[設計書トップ](../README.md)

D=デモ及び本番、P=本番初版、F=将来候補。v0.2時点の提案にv0.3の画風とv0.4の練習室を追記。下記は承認済ユーザー要求（C）、調査に基づく設計提案（P）の区別を保持する。各仕様の正本はリンク先。

| 要求ID | 要求 | 源泉 | 範囲 | 仕様 | 受入 |
|---|---|---|---|---|---|
| REQ-01 | Windowsネイティブ、D3D12、Web実行依存なし | C01,C02 | D | [TDD](../03_technical/01_engine.md) | T-17,T-32 |
| REQ-02 | 初回月の工房、カメラ・3家具 | P07/R1 | D | [ルーム](../01_game/03_rooms.md) | T-01 |
| REQ-03 | 家具選択と元プロンプト自動表示 | C03 | D | [UI](../02_ux/01_ui.md) | UX-03,T-18 |
| REQ-04 | 同じ入力欄で新規・置換・別生成 | C03 | D | [UI](../02_ux/01_ui.md) | T-09,T-18,UX-03 |
| REQ-05 | 形状複製・削除・名前変更 | C03 | D | [UI](../02_ux/01_ui.md) | T-07,T-19 |
| REQ-06 | 位置・回転・拡縮、ゴースト、取消 | C04/R2,R5 | D | [ルール](../01_game/02_rules.md) | T-08,T-22,UX-02 |
| REQ-07 | 上限家具数・部品数、差分・理由表示 | C04/P02 | D | [ルール](../01_game/02_rules.md) | T-04,T-05,T-06,T-20 |
| REQ-08 | 12室、新室作成、切替、状態独立 | C04/P02 | D | [ルーム](../01_game/03_rooms.md) | T-02,T-03,T-11 |
| REQ-09 | 室複製・削除復旧・コピー | P/R1,R8 | P | [ルーム](../01_game/03_rooms.md) | T-23,T-24 |
| REQ-10 | Undo/Redo、不可逆操作を保護 | P06/S23b | D | [データ](../03_technical/03_data.md) | T-07,T-09 |
| REQ-11 | 保存/復元、バックアップと世代管理 | P/C03,C04 | D | [データ](../03_technical/03_data.md) | T-14,T-25 |
| REQ-12 | モデルなしでもデモ生成 | P/C05 | D | [AI](../03_technical/02_ai.md) | T-01,T-12 |
| REQ-13 | 実Qwen・安全な明示導入・オフライン推論 | C05/P04 | P | [AI](../03_technical/02_ai.md) | T-12,T-26,T-27 |
| REQ-14 | 構造検証・異常出力・staleジョブ拒否 | P/C05 | D/P | [AI](../03_technical/02_ai.md) | T-13,T-21,T-28 |
| REQ-15 | 日本語IME、DPIと代替入力 | P/S23,S25,S26 | D/P | [入力](../02_ux/02_input_accessibility.md) | T-15,T-29,T-30,T-31 |
| REQ-16 | 安全なGPU資源・描画性能 | C02/P | D/P | [TDD](../03_technical/01_engine.md) | T-16,T-17 |
| REQ-17 | 複数プロジェクト・インポート/エクスポート | P | P | [データ](../03_technical/03_data.md) | T-13,T-34,T-36,T-38 |
| REQ-18 | 撮影、独自アート、低負荷設定、音量 | P/R1 | P | [アート](../02_ux/03_art_audio.md) | T-33,T-39 |
| REQ-19 | 設置モードと自由配置 | P/P03 | D | [ルール](../01_game/02_rules.md) | T-22,T-35 |
| REQ-20 | 配布物・モデル・依存の確認 | C05/P | P | [安全性](../03_technical/04_security_release.md) | T-26,T-27,T-32,T-38 |
| REQ-21 | ライブラリ（配置と元仕様の再利用） | P | P | [UI](../02_ux/01_ui.md) | T-19,T-23,UX-01 |
| REQ-22 | UIA、読みやすさ、非音声通知 | P/S23,S27 | P | [入力](../02_ux/02_input_accessibility.md) | T-29,T-37,T-39 |
| REQ-23 | 目標や勝敗を強制しない自由制作 | P/P05 | D | [GDD](../01_game/01_vision.md) | UX-05 |
| REQ-24 | 卓上・壁掛け、部屋間移動、任意依頼 | F | F | [判断](03_decisions.md) | 個別仕様策定後 |
| REQ-25 | 画風の選択、比較、UI配置、設定の独立 | C06/P08 | D/P | [画風バー](../02_ux/04_visual_styles.md) | [VS-01〜05](../03_technical/05_visual_styles.md) |
| REQ-26 | 自動で開かない練習室、実操作、再挑戦、作品への復帰 | C07/P09 | P | [練習室](../02_ux/05_tutorial.md) | [TU-01〜05](../02_ux/05_tutorial.md#受入試験) |

テスト結果テンプレート: 要求ID / Test ID / build & model revision / OS, GPU, driver, CPU, RAM, VRAM / 設定と入力 / 期待値 / 実際 / PASS・FAIL・BLOCKED / 証跡 / 再現手順 / 担当 / 次回確認。実行結果は各ビルドの Actions で確認する。
