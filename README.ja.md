# Dynamic Crosshair

[English](README.md)

Minecraft 統合版の一人称クロスヘアを変更するクライアント MOD です。初期設定では中央が空いた細い半透明の白い十字を表示し、クライアントが攻撃可能と判定したモブやプレイヤーに照準を合わせると斜め十字に切り替わります。形は [Crendgrim の Java 版 Dynamic Crosshair](https://github.com/Crendgrim/DynamicCrosshair) を参考にしています。ブロックや落ちているアイテム、攻撃範囲外の対象に合わせたときは通常時の見た目を使います。

## 導入

Windows x64 の Minecraft 統合版 1.26.60.5 と LeviLamina Client 26.60.9 が必要です。配布 ZIP の `DynamicCrosshair` フォルダをインスタンスの `mods/` に展開してください。ゲーム内で見た目を調整するには [ModMenuBE](https://github.com/AFAlimru/ModMenuBE) を導入してください。初期設定のまま使う場合はクライアントにこの MOD を入れるだけで動作します。

## ゲーム内設定

**ModMenuBE → Dynamic Crosshair → 設定** を開き、**通常時**と**攻撃対象**のそれぞれを調整します。

| 項目 | 設定値 |
| --- | --- |
| 形 | 細い十字（中央なし）、細い斜め十字（中央なし）、十字、ドット、四角、ブラケット |
| 色 | `#FFFFFF` などの16進 RGB |
| サイズ | 5〜31 GUI 単位 |

保存してワールドに戻ると反映されます。同じ画面で機能を無効にすると標準のクロスヘアに戻ります。設定の保存先は `mods/DynamicCrosshair/config/config.json` です。

表示の切り替えにはクライアントが取得できる判定を使います。サーバー独自のルールやプラグインで攻撃が無効になる場合があります。
