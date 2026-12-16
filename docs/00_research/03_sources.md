# 参考資料と根拠索引

**Prompt Room Native — v0.2 / 2026-12-16 / 設計提案（未実装）**

[設計書トップ](../README.md)

閲覧日: 2026-12-16。本文は資料の機能説明を要約し、独自の設計提案と区別した。

### ゲーム・UX

- [R1] [MakeRoom — Steam公式商品ページ](https://store.steampowered.com/app/2212670/MakeRoom/)：導入、自由制作、家具自作、操作と撮影。
- [R2] [MakeRoom — 開発者 Update 1 (Undo, and more!)](https://store.steampowered.com/news/posts/?enddate=1754926965&feed=steam_community_announcements)：2025-08-11、誤削除Undo、Esc取消、ズーム改善の発表（該当MakeRoom記事）。
- [R3] [Furnish Master — 公式サイト](https://www.furnish-master.com/)：家具配置・色／材質設定。
- [R4] [Furnish Master — Update 0.23](https://store.steampowered.com/news/posts/?enddate=1763404809&feed=steam_community_announcements)：2025-11-17、編集アクセス、プリセット、スナップの変更（該当Furnish Master記事）。
- [R5] [EA Help — The Sims 4でオブジェクトを回転する方法](https://help.ea.com/en/articles/the-sims/the-sims-4/how-to-rotate-sims-4/)：段階回転・自由回転。
- [R6] [EA — The Sims 4 Update 05/30/2023](https://www.ea.com/games/the-sims/the-sims-4/news/update-05-30-2023)：2023-05-30、コントローラーの建築モード改善とカタログ表示。
- [R7] [Unpacking 公式サイト](https://www.unpackinggame.com/)：遊び方とアクセシビリティ項目。
- [R8] [House Flipper 2 – Meet the Sandbox Mode!](https://store.steampowered.com/news/posts/?appids=613100&enddate=1697739039&feed=steam_community_announcements)：2023-10-12、開発者によるサンドボックス紹介。

### D3D12・ローカルAI

- [R9] [Microsoft Learn — DXGI_SWAP_EFFECT](https://learn.microsoft.com/windows/win32/api/dxgi/ne-dxgi-dxgi_swap_effect)
- [R10] [Microsoft Learn — Important Changes from D3D11 to D3D12](https://learn.microsoft.com/windows/win32/direct3d12/important-changes-from-directx-11-to-directx-12)
- [R11] [Microsoft Learn — Resource Binding](https://learn.microsoft.com/windows/win32/direct3d12/resource-binding)
- [R12] [Microsoft Learn — D3D12 11-on-12 sample](https://learn.microsoft.com/en-us/samples/microsoft/directx-graphics-samples/d3d12-11-on-12-sample-win32/)
- [R13] [Microsoft Learn — Executing and Synchronizing Command Lists](https://learn.microsoft.com/windows/win32/direct3d12/executing-and-synchronizing-command-lists)
- [R14] [Qwen公式 — Qwen2.5-0.5B-Instruct-GGUF](https://huggingface.co/Qwen/Qwen2.5-0.5B-Instruct-GGUF)
- [R15] [Microsoft Learn — Local AI on Windows](https://learn.microsoft.com/en-us/windows/ai/overview)
- [R16] [Microsoft Learn — Get Started with DirectML](https://learn.microsoft.com/en-us/windows/ai/directml/dml-get-started)
- [R17] [ONNX Runtime — Generate API (Preview)](https://onnxruntime.ai/docs/genai/)
- [R18] [llama.cpp — GBNF Guide](https://github.com/ggml-org/llama.cpp/blob/master/grammars/README.md)
- [R19] [Microsoft Learn — D3D12 GPU-based validation and Debug Layer](https://learn.microsoft.com/windows/win32/direct3d12/using-d3d12-debug-layer-gpu-based-validation)
- [R20] [Microsoft Learn — Use DRED to diagnose GPU faults](https://learn.microsoft.com/windows/win32/direct3d12/use-dred)

### 設計書・方法論・UX（今回追加）
- [S21] [Hunicke, LeBlanc, Zubek (2004) — MDA: A Formal Approach to Game Design and Game Research](https://aaai.org/papers/ws04-04-001-mda-a-formal-approach-to-game-design-and-game-research/)：MDAの考え方。
- [S22a] [University of Toronto CSC404 — The Design Document](https://www.cs.utoronto.ca/~sengels/csc404/lectures/DesignDocument_4up.pdf)：ゲームの操作と具体的な参考作品。
- [S22b] [Kalamazoo College COMP480/490 — GDD](https://www.cs.kzoo.edu/cs480/gdd.html)：ゲーム機構、物語、視聴覚、画面、技術。
- [S22c] [University of Bayreuth 公開教材 — The Design Document](https://medienwissenschaft.uni-bayreuth.de/wp-content/uploads/assets/Lehre/201112/Produktionsplanung/TheDesignDocument.pdf)：職種間の活用、更新され続ける設計書、QA。大学公開の教材であり大学独自の規格とは限らない。
- [S22d] [Unityホスト — Game Design Document Checklist](https://connect-prd-cdn.unity.com/20191004/4be5cf7a-c2b2-48f8-bbdb-6c0233df7a0e/Game%20Design%20Document%20Checklist.pdf)：制作計画・コンセプトアート等のチェックリスト。
- [S23] [Microsoft — Xbox Accessibility Guidelines](https://learn.microsoft.com/gaming/accessibility/guidelines)：アクセシビリティ項目の分類。
- [S23a] [Microsoft — XAG 107 Input](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/107/)：代替入力、リマッピング。
- [S23b] [Microsoft — XAG 115 Error messages and destructive actions](https://learn.microsoft.com/en-us/gaming/accessibility/xbox-accessibility-guidelines/115)：エラー、破壊的操作。
- [S24] [Tiny Glade — Steam公式商品ページ](https://store.steampowered.com/app/2198150/Tiny_Glade/)：必須目標や戦闘を設けないジオラマ制作。
- [S25] [Microsoft — About Input Method Manager](https://learn.microsoft.com/en-us/windows/win32/intl/about-input-method-manager)：IME候補ウィンドウ、合成文字。
- [S26] [Microsoft — High DPI Desktop Application Development](https://learn.microsoft.com/en-gb/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows)：Per-monitor DPI。
- [S27] [Microsoft — UI Automation Providers Overview](https://learn.microsoft.com/en-us/windows/desktop/WinAuto/uiauto-providersoverview)：カスタムコントロールのProvider。
- [S28] [Steamworks — Steam Playtest](https://partner.steamgames.com/doc/features/playtest)：Steamを選択した場合の本編から独立したプレイテスト手段。
- [S29] [Microsoft — Direct3D 12 programming guide](https://learn.microsoft.com/en-us/windows/win32/direct3d12/directx-12-programming-guide)：ネイティブ描画APIの技術資料。
- [S30] [既存Prompt Room プロトタイプ](https://github.com/Garashia/prompt-room)：Three.js版。今回、手元のソースのroom-state.js・spec.js・local-qwen-spec.jsで40家具・32部品・Web用Qwen形式を確認。ローカルコピーのGitコミットは確認できていない。本番の実装状況を示すものではない。

### 引用・適用ルール
本文のR1〜R20は前版で収集した資料、S21以降は今回の追加調査と既存原型。ゲーム情報は公式商品説明・開発者発表・ガイドに限定し、操作実測・性能・売上を推定しない。技術文書はAPI選定の参考、数値目標は自作の提案。更新日・参照日に差があるため、実装開始時にバージョン・配布条件を再確認する。

## v0.3 の追加

[画風切替の製品例・設計資料と技術資料](04_visual_styles.md)

## v0.4 の追加

[チュートリアルの比較と公開設計書](05_tutorial.md) では、ゲームの公式説明・開発記録、公開GDD、講演概要、Microsoft の指針、CHI の研究結果を区別して記載。
