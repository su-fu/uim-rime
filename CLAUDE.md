# uim-rime development notes

uim IM plugin wrapping librime. Personal/machine notes go in CLAUDE.local.md (not committed).

## Layout
- `rime.c` -> `libuim-rime.so`: thin librime C API wrapper exposing `rime-lib-*` scheme procs.
  No callbacks into scheme; `rime-lib-get-context` returns `(segments candidates highlighted page-no last-page?)`.
- `rime.scm`: IM registration, key translation (uim key -> X11 keysym, uim mask -> rime mask),
  pushes preedit/candidates to uim after every key. Candidates = current Rime page only.
- `examples/`: sample ~/.uim (Mozc <-> Rime toggle).
- `test/ptytest.py`: drives uim-fep in a pty (`IM=mozc` to start from Mozc).

## Gotchas
- SigScheme: no `define` inside `if` at top level (uim disables itself). Use
  `(define x (if (symbol-bound? 'x) x default))` for user-overridable defaults.
- pty tests need a window size; with 0 columns uim-fep crashes drawing candidates.
- `sudo make install` changes the system uim immediately; a broken rime.scm breaks every new uim-fep.
  Check with `uim-sh -e '(begin (require-module "rime") rime-schema)'` before opening terminals.
