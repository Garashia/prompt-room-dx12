# チュートリアルの調査ノート

2026-12-16 閲覧　[設計書トップ](../README.md) · [月夜のアトリエの仕様](../02_ux/05_tutorial.md)

## 調べた問い

家具を試しながら操作を覚えられるか。すでに操作できる人や、久しぶりに遊ぶ人は必要な部分だけ開けるか。間違えたり途中でやめたりしたとき、制作中の部屋を守れるか。

確認したのは公開資料。参考ゲームの社内仕様、利用者の満足度、実機での表示時間は確認していない。以下の右列は本作の設計判断である。

## ゲームの入口と中断

| 一次資料と該当箇所 | 公開資料で確認できた内容 | 本作への反映 |
|---|---|---|
| [MakeRoom のストア説明](https://store.steampowered.com/app/2212670/MakeRoom/) · About This Game | 簡単な依頼で学ぶ入口と、直接自由制作に入る選択肢を紹介。 | 起動時は普段の制作画面。短い課題は「練習」を選んだときだけ表示する。 |
| [The Sims 4 更新記事](https://www.ea.com/games/the-sims/the-sims-4/news/update-10-11-2022) · Emily Guidance System and Help Center Tips | 当時のガイドは初期状態でオン。ガイドの無効化、リセット、右上のヘルプボタンからのヒント呼び出しを説明。 | 右上に入口を一つだけ置き、何度でも再開可能にする。本作のガイドは初回も自動起動しない。 |
| [The Sims 4 修正記録](https://www.ea.com/games/the-sims/the-sims-4/news/update-01-31-2023) · Build Mode | 一部のヒントが更地化やライブラリへの保存を妨げた問題を修正したと記載。 | 案内を3Dビューや確定ボタンに重ねない。練習から戻った後の操作可否も試験する。 |
| [Factorio 開発記録 #178](https://www.factorio.com/blog/post/fff-178) · Mini-tutorials と [#361](https://www.factorio.com/blog/post/fff-361) · Unifying with mini-tutorials | #178 はテーマを絞った短いシナリオの計画。#361 はヒントとミニチュートリアルの入口をまとめ、依存関係や提案機能を組み合わせた経緯。 | 1つの練習室に課題を集める。前提条件で課題を隠したり、作業中に自動提案したりしない。 |

## 公開設計書では何をどう書くか

| 資料 | 書かれていること | 本作の設計書に残すこと |
|---|---|---|
| [The Other One 公開GDD](https://studio.ican-design.fr/wp-content/uploads/2017/05/THEOTHERONE_GDD-Light.pdf#page=38) · II.6 Level Design | 同一マップ内の最初の2区域を導入と練習に使い、後の区域で配置や難しさを変える。 | 何が目印で、どこを動かせるかを初期配置とセットで記す。初期状態に戻す範囲も決める。 |
| [Carnegie Mellon ETC の GRAVITRIX 開発記録](https://projects.etc.cmu.edu/gravitrix/week-6/) · Week 6、Game Design Document | 操作を紹介するレベルと、目標がある大きな空間を区別。操作、目標の例、終了後の遷移を別項目で記述。この時点の開発案。 | 練習と本編の境界、課題ごとの入力と達成条件、終了後に戻す内容を分けて書く。 |
| [GDC Vault の Mushroom 11 講演概要](https://www.gdcvault.com/play/1024187/Teaching-by-Design-Tips-for) | 実際のゲームのパズルで段階的に学ばせる方針。公開概要を参照。 | 操作の説明を読んだ回数に点を与えない。家具の確定結果と画風の適用を判定する。 |
| [Microsoft XAG 109](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/109) · Implementation guidelines | コア操作を試せる環境や動画を例示。静的な操作表だけでは足りず、完了後も求めに応じて再訪できることを推奨。 | 本編と同じ入力欄・配置判定・描画を使う。実行中のQwen処理とドラッグには割り込まない。全指針への適合認証は行っていない。 |

## 検証が必要な仮説

[Andersen ほか、CHI 2012](https://grail.cs.washington.edu/projects/game-abtesting/chi2012/) は複雑さの異なる3ゲームで8種類のチュートリアルを調べ、有用性がゲームによって異なると報告した。この結果から本作の最適な課題数や所要時間は決められない。

本作の仮説は、入力欄を共通にして「元の家具を変える」と「もう一つ置く」を別々に試せると、意図しない上書きが減ること。検証では練習後に別の家具で2通りの操作を頼む。入口に気づいたか、仮置きと確定を区別できたか、作業へ戻れたかも別々に記録する。[試験項目](../02_ux/05_tutorial.md#プレイ観察)を参照。
