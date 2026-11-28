# Round 86

Baseline 200268 B / RAM 6059 B. Ledger reviewed: 727 entries, one unavailable identity. Four menu-related consolidation candidates, four explicit noinline declarations. Serial-only MSX may not be active in standard measurement configuration. No master or Config.h changes. Hardware validation pending.

- r86-nes-size-navigation: `31c5ce887c9bfd3b56dd7f3827bc7d05593b7fcc` — Share ROM/RAM display-mode navigation and PC menu cleanup with exact original bounds and callback.
- r86-gba-block-label: `64b581f1023547cec432799d8ab8189fcfd3abd1` — Share block number and file-size display with final selection labels, retain cursor and delay.
- r86-n64-slot-label: `6255037ad1895956ae79f9def2829de08095c85b` — Share slot selection labels including special slots 0 and 21.
- r86-msx-serial-size: `6525fe43d4c1b1f9b5e4124db3a1a782e6fad59f` — Share serial-only ROM/RAM selection with original range and special mapper validation; may be inactive under standard display build.
- r86-navigate-menu-noinline: `3725492d32c6aa3527c3083fcc251c07ec5462bb` — Measure explicit noinline for common navigation function, matching int return and callback parameters.
- r86-gba-menu-noinline: `ad669c54c724bc7edc30dce3c26c5fd130609a1a` — Measure explicit noinline for GBA menu.
- r86-gbx-menu-noinline: `2d19ed38ea76a0fdc6e32f0bfbe6ced3965a16db` — Measure explicit noinline for GB accessory menu.
- r86-md-cart-menu-noinline: `3500f29768e509920f164f47e4f9e06b24ee4697` — Measure explicit noinline for MD cart menu.
