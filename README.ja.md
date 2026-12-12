# uim-rime

[English](README.md) | [日本語](README.ja.md) | [中文](README.zh.md)

[Rime (librime)](https://github.com/rime/librime) を [uim](https://github.com/uim/uim) から使うための入力方式プラグインです。

`uim-fep` と組み合わせると、**どの端末の中でも**（bash、vim、python、ssh 先など）中国語（簡体字）の
ピンイン入力ができます。文単位の変換と番号付きの候補選択に対応しており、X11・IBus・Fcitx は不要です。
画面キーボードで日中の文字を変換できない Android の「Linux Terminal」アプリ向けに作りましたが、
uim-fep が動く端末ならどこでも使えます。

```
$ 我现在去上班▌
1:我现在去上班 2:我现在 3:我先做 4:我先 5:我县 [1/5]     ← uim-fep のステータス行
```

## 特長
- 文全体のピンイン変換（`woxianzaiqushangban` → 我现在去上班）、ユーザー辞書の学習
- 候補は uim-fep のステータス行に表示。`1`〜`5` で選択、`-` / `=` でページ送り
- Space: 第1候補で確定、Enter: 英字のまま確定、Esc: 取り消し、BackSpace: 削除
- Rime が使わないキー（変換中でないときの Ctrl+C など）はそのままプログラムに届く
- 他の uim の IM と併用可（例: Mozc と切り替えて日本語も入力。`examples/` 参照）

## 必要なもの
Debian 13 (aarch64)、uim 1.9.6、librime 1.13 で動作確認しています。

```sh
sudo apt install build-essential pkg-config libuim-dev librime-dev \
                 rime-data-luna-pinyin uim-fep
```

## ビルドとインストール
```sh
make
sudo make install        # プラグインと rime.scm を入れて、モジュールを登録
uim-fep -u rime          # 試す
```
アンインストールは `sudo make uninstall` です。

## 設定
- スキーマは既定で `luna_pinyin_simp`。変えるときは `~/.uim` に
  `(define rime-schema "pinyin_simp")` と書きます。
- 入力のオン・オフは uim の `generic-on-key?` / `generic-off-key?` に従います。
- Rime のユーザーデータ（学習結果、`*.custom.yaml`）は `~/.config/uim-rime` に置かれます
  （`$XDG_CONFIG_HOME/uim-rime`、または `$UIM_RIME_USER_DIR`）。たとえば候補を9個表示するには、
  `~/.config/uim-rime/default.custom.yaml` を作ります:
  ```yaml
  patch:
    menu/page_size: 9
  ```
  その後 uim-fep を起動し直してください。
- `examples/uim-toggle-mozc-rime.scm`: Ctrl+Q で Mozc と Rime を切り替え、Ctrl+J で
  オン・オフする設定例です（Ctrl+Space を送れない端末向け）。

## 仕組み
`rime.scm` が uim からキーを受け取り、X11 のキーコードに変えて C のプラグイン
（`libuim-rime.so`、librime の C API を薄く包んだもの）を呼びます。キーごとに確定文字・入力中の文字
（選択中の文節は反転表示）・今のページの候補を読み出して uim の preedit / 候補 API に渡し、
uim-fep がそれを描画します。

## テスト
`test/ptytest.py` は疑似端末（pty）の中で uim-fep を動かしてキーを送ります:
```sh
python3 test/ptytest.py nihao ' '
```
注意: pty にはウィンドウサイズの設定が必要です。幅0だと uim-fep が候補描画で落ちます
（スクリプトは 80x24 を設定します）。

## ライセンス
MIT
