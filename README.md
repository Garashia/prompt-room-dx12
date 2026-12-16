# Prompt Room DX12 — 家具工房

Windows PC向けのネイティブ3D家具制作ゲーム。ブラウザ・Node.js・Three.js・Dockerを実行に必要としません。
**v0.2 / Windows x64** 設計書は [docs/README.md](docs/README.md) を参照。設計書の提案全部が完成したわけではありません。

## Windowsで起動

GitHub Actions の「Windows native build」が成功した場合、実行ページの Artifacts にある PromptRoomDX12-Windows-x64 をダウンロード・展開し、PromptRoomDX12.exe を起動してください。Actionsのアーティファクト取得にはGitHubログインが必要な場合があります。ビルド未成功の場合はEXEが存在しません。

自分でビルドする場合は Windows 11 x64、Visual Studio 2022 の C++ デスクトップ開発ワークロード、Windows SDK、CMake 3.21以上を使用します。

    cmake -S . -B build -A x64
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure
    cmake --install build --config Release --prefix out
    pwsh -File tools/Stage-QwenRuntime.ps1 -Package ./out
    .\out\PromptRoomDX12.exe

CIではWindowsのEXEビルド、ルールテスト、WARPを用いるD3D12初期化・描画・リサイズのテストを実行します。さらに非表示のWin32エディタにマウス・キー入力を送って、選択、ドラッグ、下書き、取消、他室コピーとUndoを確認します。実GPUと操作画面を使ったWindowsでのプレイ確認は未実施。GPU非対応時はWARPを試行。推奨GPU、fps、AI品質は未確定です。

## 遊び方
- 起動時は月の工房。左の家具一覧または3D家具クリックで選択すると、右の「家具をつくる」に元のプロンプトが出ます。
- 未選択時は新規生成、選択時は上書き再生成。「別家具として生成」は新しい形状を生成し、「複製」は元の仕様をコピーします。
- 生成・移動・回転・拡縮は未確定候補になります。家具は元の色で表示し、配置可能なら足元が緑、配置不可なら赤になります。下部に座標と配置できない理由を表示します。既存家具は確定まで保存データ上変更しません。
- 家具を左ドラッグし、離して位置を確認。Enterで確定、Escで取消。候補の移動先は床をクリックして指定できます。移動だけなら、編集中のプロンプトも残ります。
- 左ドラッグと矢印キーで移動します。通常は0.5 m、Shiftを押しながらで0.1 m刻み。Altを押しながらドラッグするとスナップを解除できます。
- 右ドラッグで旋回、中ドラッグでパン、ホイールでズーム。
- ビューにフォーカス中 Q/E: 回転、Enter: 確定、Esc: 取消、Ctrl+D: 複製、Ctrl+Z/Y: Undo/Redo、Ctrl+S: 保存、Home: 視点リセット、G: グリッド。
- 右の移動／回転／拡縮・確定ボタンも利用可能。日本語入力中に3Dショートカットは実行しません。
- 左の名前・サイズを指定して新規部屋を作成。S/M/Lの上限は24/40/64個、480/800/1280部品、最大12室。家具同士の重なりを許可する自由配置もあります（壁と容量制限は解除しません）。
- 「他室へコピー」で任意の行き先と残り容量を確認できます。容量不足の部屋は選べません。コピー先で位置を確かめて確定すると別の家具として追加され、Escで取り消すと元の部屋と視点に戻ります。
- 部屋複製、削除（Undo可能）、家具の名前変更、プロジェクトの保存・JSON書出・読込を実装。保存先は LocalAppData/PromptRoomDX12/project.json。自動保存と直前世代のバックアップあり。

## Qwen（任意）
GitHub Actions の配布ZIPには [llama.cpp b12977](https://github.com/ggml-org/llama.cpp/releases/tag/b12977) のWindows x64 CPU版を同梱します。ZIPを全部展開し、EXEの横に assets と runtime を置いたまま起動してください。自分でビルドする場合のみ、上記の PowerShell 7 の手順でランタイムを取得してください。デモ生成だけなら省略できます。[ビルド時の同梱処理](tools/Stage-QwenRuntime.ps1)で配布元の SHA-256 と照合します。

1. 起動時はデモ生成です。右下の「Qwenを導入」を押すと、確認後に公式 Qwen2.5-0.5B-Instruct Q4_K_M GGUF（約491 MB）を取得します。SHA-256で照合し、LocalAppData/PromptRoomDX12/models に保存します。
2. 導入直後はQwenが選択されます。再起動後は「Qwen ローカル」を選んでください。再ダウンロードは不要です。
3. 「青い立方体の小さなスツール」などと入力し、生成を押します。生成時もハッシュを確認し、候補は確定するまで保存しません。失敗時は既存家具を残し、デモへの切り替えは手動とします。

推論はCPUのみで行います。生成時間や指示への一致度はPCと指示内容で異なります。モデルは配布ファイルに含みません。作品JSONにはプロンプトが含まれるので、共有前に内容を確認してください。

モデル配布元・リビジョン:
https://huggingface.co/Qwen/Qwen2.5-0.5B-Instruct-GGUF/commit/6dd44a1fb35d11b5d1b28902876ce3cc9e882d0e
公式ファイルのSHA-256: 74a4da8c9fdbcd15bd1f6d01d621410d31c6fc00986f5eb687824e7b93d7a9db

推論は子プロセスでローカルのみを指定。出力は制限されたJSON家具データとして検証し、任意コードとして実行しません。モデルのダウンロード以外にネット接続を要求しません。第三者ランタイムの安全性自体をアプリが保証するものではありません。

## 現実装の範囲と制限
- D3D12/DXGI swap chain、depth buffer、HLSLパイプライン、6プリミティブ、カメラ、床・壁、グリッド、CPUピッキング。初期実装はCPU頂点組み立て＋フェンス同期方式で、インスタンシング・高品質影・非同期フレーム最適化は未実装。
- 衝突検出は家具全体の保守的AABB。空洞の誤検知あり。部屋間移動、卓上支持、壁掛けは未実装。
- セーブ形式は自己完結したJSON。旧Web版の直接移行、アセット共有のCOW、独立ライブラリ、プロジェクトブラウザ、撮影PNG、高度な設定・アクセシビリティ検証は未実装。
- UIはネイティブWin32コントロール。3D表示はD3D12。IMEやDPIの実機検証、色・パネルの最終調整は今後。
- この版はリリース完成品ではなく、本番に向けた初期実装。自動テストでは、実GPUでの性能や生成家具が指示どおりに見えるかは判定しません。

## テストと資料
OSに依存しないテストだけは一般的なC++20コンパイラで実行できます。

    g++ -std=c++20 -O2 -Isrc tests/core_tests.cpp -o core_tests
    ./core_tests

設計根拠・UX比較・要件追跡・QA計画: [docs/README.md](docs/README.md)。

Windowsの実モデル試験は手動ワークフローの test_qwen または main のコミットメッセージに [test-qwen] を含めて有効化します。CIの一時ディレクトリへモデルを取得して日本語の固定例を1件生成し、部品の妥当性、配置、セーブの往復を確認します。モデルや実行結果のJSONは配布物に含めません。
