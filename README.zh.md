# uim-rime

[English](README.md) | [日本語](README.ja.md) | [中文](README.zh.md)

让 [uim](https://github.com/uim/uim) 使用 [Rime (librime)](https://github.com/rime/librime) 的输入法插件。

配合 `uim-fep`，可以在**任何终端里**（bash、vim、python、ssh 等）用拼音输入简体中文，支持整句转换和
带编号的候选选择，不需要 X11、IBus 或 Fcitx。
本项目最初为 Android 的「Linux Terminal」应用编写（其屏幕键盘无法在终端中输入中日文），
但在任何能运行 uim-fep 的终端中都可以使用。

```
$ 我现在去上班▌
1:我现在去上班 2:我现在 3:我先做 4:我先 5:我县 [1/5]     ← uim-fep 状态行
```

## 功能
- 整句拼音转换（`woxianzaiqushangban` → 我现在去上班），用户词库自动学习
- 候选显示在 uim-fep 状态行；按 `1`–`5` 选择，`-` / `=` 翻页
- 空格：上屏第一个候选；回车：上屏原始字母；Esc：取消；退格：删除
- Rime 不处理的按键（如未输入时的 Ctrl+C）直接传给程序
- 可与其他 uim 输入法并用（例如与 Mozc 切换输入日文，见 `examples/`）

## 依赖
已在 Debian 13 (aarch64)、uim 1.9.6、librime 1.13 上测试。

```sh
sudo apt install build-essential pkg-config libuim-dev librime-dev \
                 rime-data-luna-pinyin uim-fep
```

## 编译与安装
```sh
make
sudo make install        # 安装插件和 rime.scm，并注册模块
uim-fep -u rime          # 试用
```
卸载：`sudo make uninstall`。

## 配置
- 默认方案为 `luna_pinyin_simp`。如需更改，在 `~/.uim` 中写
  `(define rime-schema "pinyin_simp")`。
- 输入开关使用 uim 的 `generic-on-key?` / `generic-off-key?`。
- Rime 用户数据（学习结果、`*.custom.yaml`）位于 `~/.config/uim-rime`
  （`$XDG_CONFIG_HOME/uim-rime` 或 `$UIM_RIME_USER_DIR`）。例如要显示 9 个候选，
  创建 `~/.config/uim-rime/default.custom.yaml`：
  ```yaml
  patch:
    menu/page_size: 9
  ```
  然后重新启动 uim-fep。
- `examples/uim-toggle-mozc-rime.scm`：Ctrl+Q 在 Mozc 与 Rime 之间切换，Ctrl+J 开关输入
  （适用于无法发送 Ctrl+Space 的终端）。

## 工作原理
`rime.scm` 从 uim 接收按键，转换为 X11 keysym 后调用 C 插件（`libuim-rime.so`，对 librime C API 的
薄封装）。每次按键后读取上屏文字、预编辑文字（当前选中的片段反色显示）和当前页的候选，交给 uim 的
preedit / 候选 API，由 uim-fep 绘制。

## 测试
`test/ptytest.py` 在伪终端（pty）中运行 uim-fep 并发送按键：
```sh
python3 test/ptytest.py nihao ' '
```
注意：pty 必须设置窗口大小；宽度为 0 时 uim-fep 绘制候选会崩溃（脚本会设置为 80x24）。

## 许可证
MIT
