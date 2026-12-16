# 画風切替の先行事例と設計資料

2026-12-16 閲覧。[目次](../README.md) · [今回の画面と操作](../02_ux/04_visual_styles.md)

## 何が公表されているか

以下のゲームの操作は公開説明に基づく。実プレイと社内設計書の確認は行っていない。右端の判断は Prompt Room 独自のもの。

|資料|確認できる内容|採否と理由|
|---|---|---|
|[MakeRoom のストア説明](https://store.steampowered.com/app/2212670/) About This Game|部屋の作成、カスタム家具、背景や環境に加え、撮影でフィルターやティルトシフトを使える。|制作した部屋で雰囲気を試す用途を採用。配置途中にも試せるよう常設する。撮影専用の被写界深度は別検討。|
|[The Last of Us Part II の開発元告知](https://blog.playstation.com/?p=334585) New graphics, audio, and gameplay modifiers|約30の描画モードを追加し、セル画風、8ビット風、白黒、セピアを例示。|プレイ中の画面全体を切り替える。作例やシェーダーのコードは流用しない。|
|[Minecraft の Vibrant Visuals](https://www.minecraft.net/ja-jp/vibrant-visuals-update) FAQ|ビデオ設定のリストでモードを選ぶ。見た目を変えてもゲームプレイに影響しない。|リスト選択とルールの独立を採用。制作中の比較が目的なので操作をビューに置く。|
|[No Man’s Sky の Pathfinder Update](https://www.nomanssky.com/pathfinder-update/) Photo Mode|カメラ、時刻、雲と霧、フィルターを撮影時に扱う。|今回の夕暮れや月明かりは色調処理に限定する。部屋の時刻、光源、カメラ位置は変更しない。|

## 設計書への書き方を調べた資料

|資料|原資料の記載範囲|本作で書く場所|
|---|---|---|
|[The Other One 公開GDD](https://studio.ican-design.fr/wp-content/uploads/2017/05/THEOTHERONE_GDD-Light.pdf#page=65) §11.24|メニューの分岐図で Options と解像度、V-Synch、テクスチャ品質などの関係を示す。|[画風バー](../02_ux/04_visual_styles.md)に入口、遷移、復帰、編集中の扱いを記載。|
|[Bucket of Bolts 公開GDD](https://samantharovers.github.io/Portfolio/docs/DESN1147_GDD_BucketofBolts.pdf#page=18) Menus / Settings|設定から映像と音声を変更できることを記し、プレイ中の各画面を別に記述。|作品の編集操作と表示環境の操作を分離。|
|[amedoali の公開GDDテンプレート](https://github.com/amedoali/gdd-template/blob/master/gdd.md) §4.1|Technical Art Style にシェーダーの複雑さやポスト処理の記入欄がある。制作済みのゲームの仕様例ではない。|[技術仕様](../03_technical/05_visual_styles.md)にパス数、計算、追加メモリと失敗時の扱いを記載。|

## ツールと実装資料

- [Unreal Engine の Viewport Modes](https://dev.epicgames.com/documentation/unreal-engine/viewport-modes-in-unreal-engine) の Wireframe はポリゴンの辺を表示する。本作は可視面の三角形を表示し、奥の家具の辺は透過させない。
- [Libretro の Shaders](https://docs.libretro.com/guides/shaders/) はプリセット読込と保存範囲の選択を説明。本作の初版はWindowsユーザー単位だけとする。
- Microsoft Learn の [リソース状態](https://learn.microsoft.com/en-us/windows/win32/api/d3d12/ne-d3d12-d3d12_resource_states)と[バッファへの読み戻し](https://learn.microsoft.com/en-us/windows/win32/direct3d12/readback-data-using-heaps)を、画面効果への受け渡しと検証に利用する。
