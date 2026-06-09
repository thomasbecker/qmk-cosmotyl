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
| `FLOW_TAP_TERM` | **150 ms (scoped)** | HRM within 150 ms of the previous letter → tap; **CTRL/GUI only** — Shift/ALT exempted via `get_flow_tap_term()` |
| Hold On Other Key Press | **off** | — |
| Auto Shift | on, non-alpha, 200 ms | stock Miryoku, unchanged |

One-line summary: **pure-timing config + Chordal Hold + Permissive Hold + Flow
Tap (150 ms, scoped to CTRL/GUI).** Same-hand rolls can't misfire (Chordal
Hold); opposite-hand CTRL/GUI mid-typing rolls settle as taps (Flow Tap); Shift
and ALT are exempt from Flow Tap so mid-word capitals and Option umlauts stay
reliable; intentional opposite-hand mods still fire fast on nested release.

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

### Flow Tap — enabled (scoped to CTRL/GUI)
Flow Tap forces a mod-tap to a **tap** if it's pressed within `FLOW_TAP_TERM`
(150 ms) of the **previous** key, when both keys are typing keys (the idea:
during fast typing you mean letters, not mods). It decides from press timing
alone, **ignoring how long you hold**, and resolves *before* Permissive Hold —
so for a key pressed mid-flow it overrides the nested-release rule.

This is the targeted fix for the opposite-hand mid-typing misfire Chordal Hold
can't catch (Chordal Hold only covers same-hand). The cost is the reason it was
removed once before: a mod fired fast and on purpose right after a letter
(mid-word capital, ALT umlaut, leading key of a fast shortcut) looks identical
to an accidental overlap, so Flow Tap eats it.

**Scoping (active).** Unscoped Flow Tap ate intentional mid-word capitals and
Option umlauts — `I` came out as `ti`, `?` as `t/` (the Shift key `T`
force-tapped to its letter). The `get_flow_tap_term()` override in `keymap.c`
returns 0 for Shift (`T`/`N`) and ALT (`R`/`I`), so Flow Tap now applies to
**CTRL (`S`/`E`) and GUI (`A`/`O`) only**. Shift/ALT keep fast capitals/umlauts;
their residual exposure is the narrow Permissive-Hold opposite-hand roll case
(see Tradeoffs / Diagnosing misfires). To deliberately fire a Flow-Tap'd CTRL/GUI
mod mid-flow, pause briefly (>150 ms, or >500 ms to fully reset flow).

Two built-in escape valves from the QMK source (`quantum/action_tapping.c`):
- **Hotkey guard:** if GUI/CTRL/LALT is *already held*, Flow Tap is disabled, so
  only the *leading* mod of a chord is timing-sensitive — the rest is safe.
  Shift is **not** guarded. (Miryoku uses `LALT_T` on both hands, so the LALT
  guard covers right-hand ALT too.)
- **500 ms reset:** after any pause ≥500 ms, the next key is exempt.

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
- **Intentional mid-flow mods get eaten (capitals / umlauts):** already scoped —
  Shift/ALT are exempt from Flow Tap (see "Scoped Flow Tap" below). If CTRL/GUI
  capitals still bite, exempt those keys too.
- **Flow Tap too aggressive / not enough:** tune `FLOW_TAP_TERM` (lower → fewer
  forced taps, fewer broken mods; higher → more roll protection).
- **Want Flow Tap gone entirely:** remove `#define FLOW_TAP_TERM` from
  `custom_config.h` (back to Chordal + Permissive only).

## Scoped Flow Tap (active)

Unscoped Flow Tap ate too many intentional mods (mid-word capitals, ALT
umlauts), so it's now scoped: kept for CTRL/GUI but exempt for the two mods
fired fast on purpose — **Shift (`T`/`N`)** and **ALT (`R`/`I`)** — by overriding
`get_flow_tap_term()` in the cosmotyl `keymap.c`. Returning 0 disables Flow Tap
for that key. Miryoku uses the `L`-variants on both hands
(`MIRYOKU_ALPHAS = COLEMAKDHK`), so the right-hand mods are `LSFT_T`/`LALT_T`,
not `RSFT_T`/`RALT_T`:

```c
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record,
                           uint16_t prev_keycode) {
    switch (keycode) {
        case LSFT_T(KC_T):   // left Shift home-row
        case LSFT_T(KC_N):   // right Shift home-row
        case LALT_T(KC_R):   // left ALT home-row
        case LALT_T(KC_I):   // right ALT home-row
            return 0;        // never force-tap: keep fast capitals + umlauts
    }
    if (is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode)) {
        return FLOW_TAP_TERM;
    }
    return 0;
}
```

Result: CTRL (`S`/`E`) and GUI (`A`/`O`) keep full mid-flow protection; Shift and
ALT stay fast and deliberate, leaving only the narrow Permissive-Hold
opposite-hand case as their residual misfire. `FLOW_TAP_TERM` stays defined in
`custom_config.h` — this override only changes *which* keys it applies to.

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
  `g_led_config` row.
- `d76f88e` — re-enable Flow Tap unscoped at 150 ms to kill opposite-hand
  mid-typing misfires.
- _working tree_ — scope Flow Tap to CTRL/GUI: `get_flow_tap_term()` in
  `keymap.c` exempts Shift (`T`/`N`) and ALT (`R`/`I`), fixing unscoped Flow Tap
  eating mid-word capitals/umlauts (`I`→`ti`, `?`→`t/`). **Current state.**

Branch `miryoku-latest`; nothing pushed.
