# te

A small terminal text editor written in C. No dependencies beyond a POSIX-ish libc, no ncurses, just raw terminal mode and ANSI escape codes doing all the work.

It started as a toy project to relearn how terminal editors actually work under the hood (raw mode, escape sequences, redraw loops, all that) and turned into something that's genuinely usable for quick edits over SSH.

![Text Editor](screenshot/screenshot.png)

## Features

- Basic editing: insert, delete, newlines, tabs
- Selection with Shift+arrows or Ctrl+A (select all), and word-jump with Ctrl+arrows
- Undo/redo that only tracks the rows you actually touched, not the whole file, so it stays fast even on big files
- Incremental search with Ctrl+F, hit it again to jump to the next match
- Go to line with Ctrl+G
- Preserves CRLF line endings and trailing-newline-or-not, so it doesn't quietly rewrite your file's line endings just because you opened it
- UTF-8 aware cursor movement and editing
- Handles terminal resize without falling over
- Tells you when a save actually fails instead of just pretending it worked

## Building

You need `gcc` and `make`. That's it.

```
make
```

This builds everything into `build/`, and the binary ends up at `build/te`. Nothing gets written outside of `build/`, so `make clean` (which just does `rm -rf build`) leaves your source tree exactly as it was.

## Running

```
./build/te
./build/te somefile.txt
```

If you don't pass a filename, it starts with an empty buffer. Ctrl+S will ask you for one when you try to save.

## Keybindings

| Key | Action |
|---|---|
| Ctrl+S | Save |
| Ctrl+Q | Quit (asks for confirmation if there are unsaved changes) |
| Ctrl+F | Find, press again to find the next match |
| Ctrl+G | Go to line |
| Ctrl+Z | Undo |
| Ctrl+Y | Redo |
| Ctrl+A | Select all |
| Shift+Arrows | Extend selection |
| Ctrl+Arrows | Jump by word (extends selection if held with Shift too) |
| Home / End | Start / end of line |
| Page Up / Page Down | Scroll a page |

Arrow keys move the cursor like you'd expect, and typing over a selection replaces it.

## Project layout

```
src/      all the source code
build/    build output, created when you run make
```

Each file in `src/` is split by concern rather than being one giant blob: `terminal.c` deals with raw mode and reading keys, `screen.c` handles drawing, `row.c` and `editorops.c` handle the actual text buffer, `undo.c` is the undo/redo stack, `selection.c` handles text selection, and so on. `main.c` just wires it all together.

## Known limitations

This is not meant to compete with vim or nano. There's no syntax highlighting, no config file, no plugins, no multiple buffers or split windows. It's deliberately small so the whole thing stays readable in one sitting.

## License

Do whatever you want with this. Copy it, fork it, laugh at it, use it as a doorstop. This project exists purely for learning, so there are no strings attached.
