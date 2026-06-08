# Cosmotyl Miryoku — Tap-Hold & Firmware Setup

Reference for the home-row-mod / tap-hold configuration on the hand-wired
`cosmotyl_3x5_5`, why it's set the way it is, and how to build, flash, tune,
and debug it. Last updated 2026-05-20.

## Hardware & build context

- **Keyboard:** hand-wired `cosmotyl_3x5_5` — Dactyl-style split, **40 keys**
  (3×5 alphas + 5 thumbs per hand), RP2040, rotary encoder, per-key RGB.
- **Firmware:** QMK with the **manna-harbour Miryoku** userspace, on the
  `miryoku-latest` branch of the local qmk fork.
- **Alphas:** Colemak-DH (`MIRYOKU_ALPHAS = COLEMAKDHK`), Mac clipboard.
- **Matrix:** asymmetric split — 6 rows on the master (left) half, 5 on the
  slave (right). `MATRIX_ROWS` = 12 (2×6; row 11 is unused), `MATRIX_COLS` = 5.

```bash
# Build (daily firmware)
qmk compile -kb handwired/cosmotyl_3x5_5 -km manna-harbour_miryoku

# Flash — it's a split, so run once per half (each half into bootloader:
# double-tap reset / hold BOOTSEL / hold top-left key on plug-in)
qmk flash -kb handwired/cosmotyl_3x5_5 -km manna-harbour_miryoku
```

## Home-row mods (Miryoku GACS)

| Hand | Home row | Mods |
|------|----------|------|
| Left | `A R S T` | GUI, ALT, CTRL, **SHIFT** |
| Right | `N E I O` | **SHIFT**, CTRL, ALT, GUI |

`G` and `M` (the index inner keys) have no mod. So **Shift = `T` / `N`,
ALT = `R` / `I`, CTRL = `S` / `E`, GUI = `A` / `O`**. These drive capitals,
macOS Option dead-key umlauts (`ALT`+`u` then `o` → `ö`), and Cmd/Ctrl
shortcuts — all done with the **opposite-hand** mod.

## Current tap-hold config

Defined across `users/manna-harbour_miryoku/config.h`, `custom_config.h`, and
the keyboard keymap `keymap.c`.

| Setting | Value | Effect |
|---|---|---|
| `TAPPING_TERM` | **200 ms** | A home-row key becomes a mod only if held past 200 ms |
| `QUICK_TAP_TERM` | **0** | No tap-then-hold auto-repeat; allows instant tap→hold re-press |
| `CHORDAL_HOLD` | **on** | Same-hand chords settle as **taps** (roll protection) |
| `chordal_hold_layout` | explicit map | Alphas L/R by hand, thumbs/extras `*` (exempt) |
| `PERMISSIVE_HOLD` | **on** | A key tapped+released during the hold settles the mod as a hold |
| Flow Tap | **off** | (intentionally removed — see below) |
| Hold On Other Key Press | **off** | — |
| Auto Shift | on, non-alpha, 200 ms | stock Miryoku, unchanged |

One-line summary: **original pure-timing config + Chordal Hold + Permissive
Hold, no Flow Tap.** Same-hand rolls can't misfire; intentional opposite-hand
mods fire fast (on nested release) without waiting the full term.

## How each mechanism works

A home-row key is a **mod-tap**: tap = letter, hold = modifier. The firmware
must decide which while keys are still overlapping. The settings below tune that
decision.

### Tapping term (the baseline)
With nothing else, the key is a hold only if held longer than `TAPPING_TERM`
(200 ms); otherwise a tap. Decided by the clock alone.

### Chordal Hold — the "opposite-hands" rule (smart roll protection)
When another key is pressed during the hold, Chordal Hold checks handedness:
- **Same hand** → settle the mod-tap as a **tap** (this is where roll misfires
  happen, so they're eliminated structurally).
- **Opposite hand** → no new behavior; defer to timing / Permissive Hold.

This is the targeted protection: it only neutralizes same-hand rolls and never
interferes with the opposite-hand mods used for capitals/umlauts/shortcuts.

**Handedness map (`chordal_hold_layout` in keymap.c).** QMK auto-derives
handedness from key geometry, but on this board the auto-guess is wrong: the
`x=5` column lands on the midline and is marked `*` (ambiguous), and the left
thumbs (physically at x=5,6) get labelled `R`. Both cause misfires
(right-hand rolls allowed to hold; thumb layer-holds broken). The explicit map
fixes it — alphas `L`/`R` by hand, every thumb/extra/encoder `*` (exempt, so
thumb layer-holds work in any chord direction).

### Permissive Hold — fast intentional mods
Adds: if you **press and release** another key while holding the mod-tap (a
complete nested tap), settle the mod as a **hold immediately**, without waiting
the term. The decision becomes **release order**:
- Release the other key **first** (nested) → **mod** (e.g. capital).
- Release the mod-tap **first** (rolled) → **tap** (two letters).

This matches finger intent: for a capital you let go of the letter before
Shift; for a fast roll you let go of the first key first.

### Flow Tap — removed, and why
Flow Tap forces a mod-tap to a **tap** if it's pressed within ~150 ms of the
**previous** key (the idea: during fast typing you mean letters, not mods).
It decides from press timing alone, **ignoring how long you hold**.

That broke this setup: firing a mod fast and on purpose right after a letter
(capital, ALT umlaut, Cmd shortcut) looks identical to an accidental overlap,
so Flow Tap ate the intentional mods (`nt` instead of `T`, failed umlauts and
shortcuts). Chordal Hold covers the real misfire case (same-hand rolls) without
that penalty, so Flow Tap was removed.

### Eagerness ordering, for reference
Flow Tap (forces tap) ← Default (timing) → Permissive Hold (nested release →
hold) → Hold On Other Key Press (any nested press → hold, most eager).

## Tradeoffs of the current config

1. **Mods need a held nest, not a flick.** Permissive Hold fires a mod on a
   nested press+release; a mod with *no* second key still waits the 200 ms term.
2. **Opposite-hand roll misfire risk.** Permissive Hold can misfire if you
   release the second key before the mod on an opposite-hand bigram whose first
   key is a mod. Chordal Hold doesn't help here (it only covers same hand).
   Watch list below.
3. **Same-hand mod+key combos are impossible** (Chordal Hold forces them to
   taps). Always use the opposite-hand mod for shortcuts — Miryoku is designed
   that way anyway.
4. **Single global tapping term** (no per-finger tuning).
5. **Auto Shift adds a hold** for shifted symbols/numbers (stock, unchanged).

## Diagnosing misfires

Permissive Hold's failure mode is an **opposite-hand bigram whose first key is a
home-row mod, when the second key is released first**:

| Mod (keys) | Misfire looks like | Watch words |
|---|---|---|
| Shift (`T`,`N`) | stray Capital mid-word | **th**e, **to**, **an**, **nd**, i**t** |
| Gui/Cmd (`A`,`O`) | Cmd+letter (menu/app shortcut) | **or**, **of**, **an** |
| Ctrl (`S`,`E`) | Ctrl+letter | **se**, **es**, **er**, **ed** |
| Alt/Opt (`R`,`I`) | special char / dead key (macOS Option) | **re**, **ro**, **it** |

To capture one exactly, flash the **debug build** and watch the console:

```bash
make handwired/cosmotyl_3x5_5:manna-harbour_miryoku COSMOTYL_DEBUG=yes  # both halves
qmk console
```

It logs each home-row key resolving as tap vs hold with timestamps, so the
press/release overlap is visible. Fixes from there are usually: a per-chord
`get_chordal_hold()` exception, marking a key, or nudging the term.

## Tuning levers

- **Mods feel laggy / want them snappier:** already on (Permissive Hold). Could
  also lower `TAPPING_TERM` (e.g. 180) for the no-second-key case.
- **Opposite-hand roll misfires too often:** drop `PERMISSIVE_HOLD` (back to
  pure timing + Chordal Hold — intentional mods then need a deliberate hold), or
  add targeted `get_chordal_hold()` exceptions for the offending bigrams.
- **Accidental mods during fast typing return:** consider re-introducing Flow
  Tap but excluding Shift/ALT (the keys used for fast intentional mods) via
  `get_flow_tap_term()`.

## Other firmware changes (this work)

- **Debug/console off in the daily build.** `keyboard_post_init_user` had
  `debug_enable`/matrix/keyboard/mouse forced on plus per-frame `dprintf`s
  (input-latency overhead). Now gated behind `COSMOTYL_DEBUG` and stripped;
  `console`/`command` are off in `keyboard.json` and re-enabled only by the
  `COSMOTYL_DEBUG=yes` build via the keymap `rules.mk`.
- **`LAYOUT` moved to `keyboard.json` (data-driven).** Cleared the
  `☒ layout macro defined in .h` warning. The generated matrix was verified
  identical to the old `.h` (`MATRIX_ROWS` still 12, rows 0–10 unchanged) — no
  keys remapped. `cosmotyl_3x5_5.h` is now just the include.
- **`g_led_config`:** added the missing encoder matrix row (11 rows to match
  `MATRIX_ROWS`), correcting a latent off-by-one in the reactive LED map.
- **`led_config` parse warning remains** and is cosmetic: QMK's info parser
  computes `matrix_size.rows = 6` from the master's pins, but the real split
  matrix is 11 rows, so the C `g_led_config` can never satisfy its `== rows`
  check. Only a full data-driven `rgb_matrix.layout` migration would clear it;
  not worth it (the existing LED position data is internally inconsistent and
  RGB works fine for solid-colour / per-layer use).

## Commit history

- `5f47c35` — first tap-hold pass (Flow Tap + Chordal + Permissive, 180 ms).
- `c64d16e` — drop Flow Tap, restore 200 ms term, data-driven LAYOUT,
  `g_led_config` row. **Current state.**

Branch `miryoku-latest`; nothing pushed.
