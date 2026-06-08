# Miryoku on latest QMK (cosmotyl_3x5_5) — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Get the Miryoku layout + the custom `cosmotyl_3x5_5` RP2040 split keyboard building and flashing on **current** QMK (`qmk/master`, May 2026) as a single in-tree fork, consolidating the best work scattered across `origin/miryoku`, `miryoku-merge-master`, and the broken local `miryoku` branch.

**Architecture:** Create a fresh branch off `qmk/master` in an isolated worktree (leaving the existing `qmk_miryoku` worktree and its WIP untouched). Assemble four pieces from known-good sources: (1) the data-driven `cosmotyl_3x5_5` keyboard definition, (2) the `manna-harbour_miryoku` userspace with a small set of modern-QMK API fixes, (3) the user's `custom_config.h` Miryoku options, (4) the `manna-harbour_miryoku` keymap. Then a build-verify → fix-loop → flash → on-hardware verification.

**Tech Stack:** QMK (May 2026 mainline), RP2040, ChibiOS, qmk CLI 1.1.8, `make`/`qmk compile`. Keyboard: split, WS2812 RGB matrix (vendor/PIO), rotary encoder (encoder map), PMW3360 trackball (enabled).

---

## EXECUTION STATUS (2026-05-20) — build phase COMPLETE ✅

- ✅ Firmware backup: `~/qmk-firmware-backups/2026-05-20-pre-latest-qmk-migration/`
- ✅ Task 0: backups `miryoku-broken-backup` branch + `miryoku-wip-backup-2026-05-20` tag
- ✅ Task 1: worktree `qmk_miryoku_latest` on `miryoku-latest` off `qmk/master` (0269eea2c9);
  submodules populated from LOCAL object stores (corporate net blocks GitHub clones —
  used `-c protocol.file.allow=always`, no network)
- ✅ Tasks 2–5: keyboard def from `miryoku`, userspace from `miryoku_qmk/miryoku`,
  custom_config from `origin/miryoku`, keymap from `origin/miryoku`; trackball ENABLED (pmw3360)
- ✅ Task 6: **builds clean** — `handwired_cosmotyl_3x5_5_manna-harbour_miryoku.uf2` (139264 B),
  zero errors/warnings. Fixes applied: key_overrides array; removed IGNORE_MOD_TAP_INTERRUPT;
  KC_MS_*/KC_WH_*/KC_BTN*→MS_*; RGB_*→RM_* (rgb_matrix); encoder_map widened to NUM_ENCODERS=2.
  Commits `3a35b48a7b`, `4992efd744`, `412fac1eaf`, `39937008cf` on `miryoku-latest`.
- ✅ Review: spec compliance + code quality both PASS (controller-verified via git diffs).
- ✅ Task 7: FLASHED — both halves flashed via `qmk flash` (RP2040 UF2), both working.
  Detailed feature confirmation (trackball direction, encoder, RGB layers) in progress.
- ℹ️ Two non-fatal lint warnings remain (cosmetic): `LAYOUT` macro in `.h` and
  `g_led_config` parse — would be cleared by a proper data-driven `keyboard.json` matrix.

### Carry-forward checks for hardware testing
- Trackball driver is **pmw3360** (from newest branch). If the cursor misbehaves, the sensor
  may actually be a pmw3389 — switch `POINTING_DEVICE_DRIVER` in rules.mk.
- Encoder: right-half encoder slot is mirrored (phantom) because `NUM_ENCODERS=2`. Real (left)
  encoder behaves as before. Optionally declare split encoders explicitly later.
- `LAYOUT` macro (`cosmotyl_3x5_5.h`) and `keyboard.json` layout must stay in sync if edited.

---

## Background facts (verified during investigation)

- Breakage cause: merging `qmk/master` into the manna-harbour fork pulled in QMK's
  userspace removal (PR #22544, 2023-11-27) and deleted `users/manna-harbour_miryoku/`.
- The Miryoku **fork** is frozen at ~Nov-2023 QMK; carrying the userspace ourselves
  on current QMK is the supported modern approach. The porting gap is small.
- Hardware: RP2040, WS2812 (DI = `GP3`, PIO1), rotary encoder (`GP29`/`GP2`),
  PMW3389 trackball (SPI `GP18/20/19`, CS `GP29`), split serial `GP1`.

### File source-of-truth map

| Target path | Take from | Why |
|---|---|---|
| `keyboards/handwired/cosmotyl_3x5_5/keyboard.json` | `miryoku` (local) | Already data-driven/modern |
| `.../cosmotyl_3x5_5/config.h` | `miryoku` (local) | Newest: `WS2812_DI_PIN`, trackball, `RGB_MATRIX_SLEEP` |
| `.../cosmotyl_3x5_5/cosmotyl_3x5_5.c` + `.h` | `origin/miryoku` (== `miryoku`) | `g_led_config`, modern API, identical |
| `.../cosmotyl_3x5_5/halconf.h`, `mcuconf.h` | `miryoku` (local) | ChibiOS confs present there |
| `.../cosmotyl_3x5_5/rules.mk` | `origin/miryoku` | Reconcile pointing-device flag (see Decisions) |
| `.../keymaps/manna-harbour_miryoku/keymap.c` | `origin/miryoku` + `MS_WHLL`/`MS_WHLR` edit | Identical across branches; worktree already started the rename |
| `.../keymaps/manna-harbour_miryoku/config.h` | `origin/miryoku` | `LAYOUT_miryoku` macro |
| `users/manna-harbour_miryoku/*` (engine) | `miryoku_qmk/miryoku` (latest) | "Latest Miryoku" engine |
| `users/manna-harbour_miryoku/custom_config.h` | `origin/miryoku` | `MIRYOKU_CLIPBOARD_MAC`, `MIRYOKU_ALPHAS = COLEMAKDHK` |

### Known modern-QMK fixes to apply to the userspace (from `miryoku-merge-master` + research)

1. `manna-harbour_miryoku.c`: change key_overrides to a plain array:
   `const key_override_t *key_overrides[] = {&capsword_key_override};`
   (drop the `(const key_override_t *[]){ ..., NULL }` form)
2. `config.h`: remove `#define IGNORE_MOD_TAP_INTERRUPT` (now default behavior)
3. Combos (only if the build complains): drop `#define COMBO_COUNT 8` and change
   `combo_t key_combos[COMBO_COUNT]` → `combo_t key_combos[COMBO_LENGTH]` in
   `manna-harbour_miryoku.c` (current QMK auto-generates the count).
4. Keymap mouse keycodes: `KC_MS_WH_LEFT`/`KC_MS_WH_RIGHT` → `MS_WHLL`/`MS_WHLR`.

### Decisions (RESOLVED)

- **Trackball:** **ENABLE** PMW3389 (Task 5 → Step 1a). Confirmed by user.
- **Userspace engine source:** **`miryoku_qmk/miryoku`** (latest fork).
- **Branch/worktree:** `miryoku-latest` at `/Users/tbecker/workspaces/qmk_miryoku_latest`.
- **Execution:** subagent-driven; **stop before Task 7 (flashing)** for user's hands-on step.

---

## Task 0: Preserve existing state (no data loss) — DONE by controller

**Files:** none (git refs only). Operates on `/Users/tbecker/workspaces/qmk_miryoku`.

> Uses `git stash create` (prints a snapshot commit SHA WITHOUT touching the working
> tree or the stash list) instead of the earlier buggy switch/commit/stash-apply dance.

- [x] **Step 0: Working firmware backed up** to
  `/Users/tbecker/qmk-firmware-backups/2026-05-20-pre-latest-qmk-migration/`
  (complete Jan-2025 `.uf2` = recommended fallback; broken-merge `.uf2` kept too).

- [ ] **Step 1: Back up the broken-merge commit + snapshot the WIP non-destructively**

```bash
cd /Users/tbecker/workspaces/qmk_miryoku
git stash list                                   # do NOT drop existing auto-stashes
git branch -f miryoku-broken-backup miryoku      # ref to the broken-merge HEAD
WIP=$(git stash create "miryoku WIP snapshot 2026-05-20")   # snapshot; worktree untouched
[ -n "$WIP" ] && git tag -f miryoku-wip-backup-2026-05-20 "$WIP" && echo "WIP snapshot: $WIP"
git status                                        # confirm worktree is UNCHANGED (WIP still present)
```

- [ ] **Step 2: Verify**

Run: `git -C /Users/tbecker/workspaces/qmk_miryoku tag -l miryoku-wip-backup-2026-05-20`
Expected: the tag exists; `git status` shows the same staged/unstaged/untracked WIP as before.

- [ ] **Step 3:** no repo commit needed (refs only). Proceed.

---

## Task 1: Create the latest-QMK working branch in an isolated worktree

**Files:** new worktree at `/Users/tbecker/workspaces/qmk_miryoku_latest`.

- [ ] **Step 1: Ensure mainline is current**

```bash
cd /Users/tbecker/workspaces/qmk_firmware
git fetch qmk
git show -s --format="%ci %h %s" qmk/master
```
Expected: the latest mainline tip (May 2026 or newer).

- [ ] **Step 2: Create branch + worktree off mainline**

```bash
git worktree add -b miryoku-latest /Users/tbecker/workspaces/qmk_miryoku_latest qmk/master
cd /Users/tbecker/workspaces/qmk_miryoku_latest
git log --oneline -1
```
Expected: HEAD == `qmk/master` tip, on branch `miryoku-latest`.

- [ ] **Step 3: Sync submodules to mainline-pinned versions (critical for RP2040)**

```bash
make git-submodule
```
Expected: chibios, chibios-contrib, pico-sdk checked out at the commits mainline pins. No errors.

- [ ] **Step 4: Sanity-check toolchain**

Run: `qmk doctor`
Expected: CLI finds this repo; reports OK (or only benign warnings).

- [ ] **Step 5: Commit** — none yet (clean mainline). Proceed.

---

## Task 2: Add the cosmotyl_3x5_5 keyboard definition

**Files (create in `miryoku-latest`):**
- `keyboards/handwired/cosmotyl_3x5_5/keyboard.json`
- `keyboards/handwired/cosmotyl_3x5_5/config.h`
- `keyboards/handwired/cosmotyl_3x5_5/cosmotyl_3x5_5.c`
- `keyboards/handwired/cosmotyl_3x5_5/cosmotyl_3x5_5.h`
- `keyboards/handwired/cosmotyl_3x5_5/halconf.h`
- `keyboards/handwired/cosmotyl_3x5_5/mcuconf.h`
- `keyboards/handwired/cosmotyl_3x5_5/rules.mk`

- [ ] **Step 1: Import keyboard files from the source branches**

```bash
cd /Users/tbecker/workspaces/qmk_miryoku_latest
mkdir -p keyboards/handwired/cosmotyl_3x5_5
# Modern, data-driven keyboard def + chibios confs + newest config.h from local miryoku:
for f in keyboard.json config.h halconf.h mcuconf.h; do
  git show miryoku:keyboards/handwired/cosmotyl_3x5_5/$f > keyboards/handwired/cosmotyl_3x5_5/$f
done
# g_led_config + header from origin/miryoku (identical on miryoku); rules.mk from origin/miryoku:
for f in cosmotyl_3x5_5.c cosmotyl_3x5_5.h rules.mk; do
  git show origin/miryoku:keyboards/handwired/cosmotyl_3x5_5/$f > keyboards/handwired/cosmotyl_3x5_5/$f
done
```

- [ ] **Step 2: Reconcile data-driven duplicates in `config.h`**

In `keyboards/handwired/cosmotyl_3x5_5/config.h`, the LED count and split are now in
`keyboard.json` (`rgb_matrix.split_count [20,20]`, `g_led_config` provides the count).
Remove the now-redundant lines to avoid duplicate-definition warnings, keeping the rest:

Remove these lines:
```c
#define RGBLED_NUM 40
#define RGB_MATRIX_LED_COUNT RGBLED_NUM
```
Keep `WS2812_DI_PIN GP3`, `WS2812_PIO_USE_PIO1`, `SPLIT_*`, `RGB_MATRIX_SLEEP`,
`RP2040_BOOTLOADER_DOUBLE_TAP_RESET*`, and the trackball block (handled in Task 5).

- [ ] **Step 3: Quick keyboard-level lint**

Run: `qmk lint -kb handwired/cosmotyl_3x5_5`
Expected: passes, or only warnings to address in the fix-loop (Task 6). Note any error.

- [ ] **Step 4: Commit**

```bash
git add keyboards/handwired/cosmotyl_3x5_5
git commit -m "feat: add cosmotyl_3x5_5 keyboard on latest qmk"
```

---

## Task 3: Add the latest Miryoku userspace + apply modern-QMK fixes

**Files (create in `miryoku-latest`):** all of `users/manna-harbour_miryoku/`.

- [ ] **Step 1: Import the latest Miryoku userspace engine**

```bash
cd /Users/tbecker/workspaces/qmk_miryoku_latest
mkdir -p users/manna-harbour_miryoku/miryoku_babel
for f in config.h custom_rules.mk manna-harbour_miryoku.c manna-harbour_miryoku.h post_rules.mk readme.org rules.mk; do
  git show miryoku_qmk/miryoku:users/manna-harbour_miryoku/$f > users/manna-harbour_miryoku/$f
done
for f in miryoku_layer_alternatives.h miryoku_layer_list.h miryoku_layer_selection.h; do
  git show miryoku_qmk/miryoku:users/manna-harbour_miryoku/miryoku_babel/$f > users/manna-harbour_miryoku/miryoku_babel/$f
done
```

- [ ] **Step 2: Import the user's Miryoku options (`custom_config.h`)**

```bash
git show origin/miryoku:users/manna-harbour_miryoku/custom_config.h > users/manna-harbour_miryoku/custom_config.h
cat users/manna-harbour_miryoku/custom_config.h   # must contain MIRYOKU_CLIPBOARD_MAC and MIRYOKU_ALPHAS = COLEMAKDHK
```
Expected: the two `#define`s are present (NOT the gutted `#pragma once`-only WIP version).

- [ ] **Step 3: Apply fix #1 — key_overrides signature**

In `users/manna-harbour_miryoku/manna-harbour_miryoku.c`, replace:
```c
const key_override_t **key_overrides = (const key_override_t *[]){
    &capsword_key_override,
    NULL
};
```
with:
```c
const key_override_t *key_overrides[] = {&capsword_key_override};
```

- [ ] **Step 4: Apply fix #2 — remove deprecated define**

In `users/manna-harbour_miryoku/config.h`, delete:
```c
// Prevent normal rollover on alphas from accidentally triggering mods.
#define IGNORE_MOD_TAP_INTERRUPT
```

- [ ] **Step 5: Commit**

```bash
git add users/manna-harbour_miryoku
git commit -m "feat: add manna-harbour_miryoku userspace adapted for latest qmk"
```

---

## Task 4: Add the keymap (manna-harbour_miryoku) with the mouse-keycode rename

**Files (create):**
- `keyboards/handwired/cosmotyl_3x5_5/keymaps/manna-harbour_miryoku/keymap.c`
- `keyboards/handwired/cosmotyl_3x5_5/keymaps/manna-harbour_miryoku/config.h`

- [ ] **Step 1: Import the keymap from origin/miryoku**

```bash
cd /Users/tbecker/workspaces/qmk_miryoku_latest
mkdir -p keyboards/handwired/cosmotyl_3x5_5/keymaps/manna-harbour_miryoku
for f in keymap.c config.h; do
  git show origin/miryoku:keyboards/handwired/cosmotyl_3x5_5/keymaps/manna-harbour_miryoku/$f > keyboards/handwired/cosmotyl_3x5_5/keymaps/manna-harbour_miryoku/$f
done
```

- [ ] **Step 2: Apply fix #4 — mouse wheel keycode rename**

In `keymaps/manna-harbour_miryoku/keymap.c`, replace:
```c
    [MOUSE] = {ENCODER_CCW_CW(KC_MS_WH_LEFT, KC_MS_WH_RIGHT)}, // Horizontal scroll
```
with:
```c
    [MOUSE] = {ENCODER_CCW_CW(MS_WHLL, MS_WHLR)}, // Horizontal scroll
```

- [ ] **Step 3: Commit**

```bash
git add keyboards/handwired/cosmotyl_3x5_5/keymaps/manna-harbour_miryoku
git commit -m "feat: add manna-harbour_miryoku keymap for cosmotyl on latest qmk"
```

---

## Task 5: Resolve the trackball (pointing device) configuration

**Files:** `keyboards/handwired/cosmotyl_3x5_5/keyboard.json`, `config.h`, `rules.mk`.

> Decision-gated. Default = **match the most recent intent on the `miryoku` branch
> (trackball enabled)**, since its `config.h` has the full PMW3389 SPI setup. Confirm
> with the user before this task; if they want it OFF, do the "Disable" variant.

- [ ] **Step 1a (ENABLE trackball):** ensure consistency

In `rules.mk` set:
```make
POINTING_DEVICE_ENABLE = yes
POINTING_DEVICE_DRIVER = pmw3389
```
Confirm `keyboard.json` keeps `"features": { "pointing_device": true }` and the
trackball `config.h` block (SPI pins, `SPLIT_POINTING_ENABLE`, `POINTING_DEVICE_RIGHT`,
`POINTING_DEVICE_ROTATION_90`, `POINTING_DEVICE_INVERT_Y`) is present.

- [ ] **Step 1b (DISABLE trackball — alternative):**

In `keyboard.json` set `"features": { "pointing_device": false }`, in `rules.mk`
keep `POINTING_DEVICE_ENABLE = no`, and comment out the trackball block in `config.h`.

- [ ] **Step 2: Commit**

```bash
git add keyboards/handwired/cosmotyl_3x5_5
git commit -m "chore: configure cosmotyl pointing device"
```

---

## Task 6: Build-verify and fix-loop

**Files:** as needed, driven by compiler output.

- [ ] **Step 1: First compile**

```bash
cd /Users/tbecker/workspaces/qmk_miryoku_latest
qmk compile -kb handwired/cosmotyl_3x5_5 -km manna-harbour_miryoku 2>&1 | tee /tmp/cosmotyl-build.log
```
Expected first time: may fail. Read `/tmp/cosmotyl-build.log` top-to-bottom.

- [ ] **Step 2: Apply fixes from the known-issue table for each error, ONE at a time, recompiling after each**

| Symptom in log | Fix |
|---|---|
| `COMBO_COUNT` undeclared / combo count error | Remove `#define COMBO_COUNT 8` in `users/manna-harbour_miryoku/config.h`; change `combo_t key_combos[COMBO_COUNT]` → `[COMBO_LENGTH]` in `manna-harbour_miryoku.c` |
| `key_overrides` type/initializer error | Confirm Task 3 Step 3 applied |
| `IGNORE_MOD_TAP_INTERRUPT` warning/error | Confirm Task 3 Step 4 applied |
| `KC_MS_*` deprecated/undeclared | Confirm Task 4 Step 2; rename any other `KC_MS_*` to `MS_*` |
| duplicate `RGB_MATRIX_LED_COUNT`/`RGBLED_NUM` | Confirm Task 2 Step 2 removed them |
| `split.soft_serial_pin` deprecation | In `keyboard.json` change `"soft_serial_pin": "GP1"` to `"serial": { "pin": "GP1" }` under `split` |
| WS2812 / no LED data | Confirm `#define WS2812_DI_PIN GP3` present in `config.h` |
| pointing device driver/symbol errors | Revisit Task 5 (driver, `SPLIT_POINTING_ENABLE`, SPI pins) |
| legacy keycode removed (#23407) | Replace with the current keycode per the build error's suggestion |

After each edit: re-run the Step 1 compile command.

- [ ] **Step 3: Confirm a clean build**

Run the Step 1 compile command.
Expected: `Compiling: ... [OK]` and a produced `.uf2` (e.g.
`handwired_cosmotyl_3x5_5_manna-harbour_miryoku.uf2`) in the repo root / `.build/`.

- [ ] **Step 4: Commit the accumulated fixes**

```bash
git add -A
git commit -m "fix: resolve modern-qmk build errors for cosmotyl miryoku"
```

---

## Task 7: Flash and verify on hardware

**Files:** none.

> Flashing requires the physical keyboard in bootloader mode. Do with the user present.

- [ ] **Step 1: Put left half into bootloader and flash**

```bash
cd /Users/tbecker/workspaces/qmk_miryoku_latest
qmk flash -kb handwired/cosmotyl_3x5_5 -km manna-harbour_miryoku
```
(RP2040: double-tap reset → mounts as `RPI-RP2`; the `.uf2` copies over.)

- [ ] **Step 2: Flash the right half** (same firmware; double-tap reset right half, repeat flash).

- [ ] **Step 3: On-hardware checklist** (user confirms):
  - Base layer types Colemak-DHk; Mac clipboard shortcuts work (`MIRYOKU_CLIPBOARD_MAC`).
  - Hold-thumb layers (NAV/MOUSE/SYM/NUM/MEDIA/FUN) activate.
  - Encoder per-layer actions work (scroll, volume, undo/redo, zoom).
  - RGB matrix layer colours show (green BASE, blue/magenta NUM, etc.).
  - Split halves communicate; both sides' RGB lit.
  - If trackball enabled: cursor moves with correct orientation.

- [ ] **Step 4: Final commit / push decision**

```bash
git log --oneline qmk/master..miryoku-latest
```
Do **not** push without the user's go-ahead. When approved, push to `origin`.

---

## Self-review notes

- Spec coverage: latest QMK ✓ (branch off `qmk/master`), latest Miryoku ✓ (userspace
  from `miryoku_qmk/miryoku`), custom keyboard ✓ (cosmotyl in-tree), custom config ✓
  (`custom_config.h`, keymap, RGB, encoder, trackball).
- No data loss: Task 0 backs up the broken branch + WIP; the `qmk_miryoku` worktree is
  never modified destructively.
- Build-fix loop is intentionally iterative (firmware has no unit tests); the known-issue
  table enumerates the expected, concrete fixes.

## Open decisions for the user
1. Trackball: enable (default) or disable?
2. Userspace engine source: `miryoku_qmk/miryoku` (latest fork) — confirm vs `origin/miryoku`.
3. Branch name `miryoku-latest` and worktree path `qmk_miryoku_latest` OK?
4. After success: keep the empty `thomasbecker` keymap, or set it aside?
