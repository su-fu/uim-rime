# uim-rime

[English](README.md) | [日本語](README.ja.md) | [中文](README.zh.md)

A [uim](https://github.com/uim/uim) input method plugin for [Rime (librime)](https://github.com/rime/librime).

With `uim-fep` it gives you Simplified Chinese pinyin input with **sentence conversion and numbered
candidates inside any terminal** — bash, vim, python, ssh — with no X11, IBus or Fcitx.
It was written for the Android "Linux Terminal" app, where the on-screen keyboard cannot compose
CJK text, but it works in any terminal where uim-fep runs.

```
$ 我现在去上班▌
1:我现在去上班 2:我现在 3:我先做 4:我先 5:我县 [1/5]     ← uim-fep status line
```

## Features
- Whole-sentence pinyin conversion (`woxianzaiqushangban` → 我现在去上班), learning user dictionary
- Candidates shown in the uim-fep status line; select with `1`–`5`, page with `-` / `=`
- Space: commit first candidate, Enter: commit raw letters, Esc: cancel, BackSpace: delete
- Keys Rime does not use (e.g. Ctrl+C when not composing) pass through to the program
- Works alongside other uim IMs (e.g. switch with Mozc for Japanese, see `examples/`)

## Requirements
Tested on Debian 13 (aarch64), uim 1.9.6, librime 1.13.

```sh
sudo apt install build-essential pkg-config libuim-dev librime-dev \
                 rime-data-luna-pinyin uim-fep
```

## Build and install
```sh
make
sudo make install        # installs the plugin and rime.scm, registers the module
uim-fep -u rime          # try it
```
Uninstall with `sudo make uninstall`.

## Configuration
- Schema: `luna_pinyin_simp` by default. Change it in `~/.uim`:
  `(define rime-schema "pinyin_simp")`
- Input on/off uses uim's `generic-on-key?` / `generic-off-key?`.
- Rime user data (learned words, `*.custom.yaml`) lives in `~/.config/uim-rime`
  (`$XDG_CONFIG_HOME/uim-rime`, or `$UIM_RIME_USER_DIR`). For example, to show 9 candidates,
  create `~/.config/uim-rime/default.custom.yaml`:
  ```yaml
  patch:
    menu/page_size: 9
  ```
  then restart uim-fep.
- `examples/uim-toggle-mozc-rime.scm`: Ctrl+Q switches between Mozc and Rime,
  Ctrl+J turns input on/off (for terminals that cannot send Ctrl+Space).

## How it works
`rime.scm` receives keys from uim, converts them to X11 keysyms and calls the C plugin
(`libuim-rime.so`), a thin wrapper around the librime C API. After every key it reads back the
commit text, preedit (selected segment shown reversed) and the current candidate page, and hands
them to uim's preedit / candidate API, which uim-fep draws.

## Testing
`test/ptytest.py` runs uim-fep in a pseudo terminal and sends keys:
```sh
python3 test/ptytest.py nihao ' '
```
Note: the pty must have a window size; uim-fep crashes drawing candidates with 0 columns
(the script sets 80x24).

## License
MIT
