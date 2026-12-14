# cc2600 manual

A simple guide to make Atari 2600 games in C with [cc2600](https://github.com/steux/cc2600):
install the compiler on Linux, then build three examples.

- **[cc2600_manual.pdf](cc2600_manual.pdf)**: the manual (English)
- **examples/**: the source code and the ROMs
  - `hello.c` - Hello World
  - `catcher.c` - Star Catcher, a mini game
  - `dotdash.c` - Dot Dash, a dot-eating game in one corridor
  - `position.h` - helper to place sprites at any X position

Install cc2600 (Rust and dasm are needed, see the manual):

    git clone https://github.com/steux/cc2600.git
    cd cc2600
    cargo build --release
    sudo cp target/release/cc2600 /usr/local/bin/

Compile an example:

    cc2600 -I ~/cc2600/headers -I . -o catcher.bin catcher.c
    stella catcher.bin

(c) 2026 JCV
