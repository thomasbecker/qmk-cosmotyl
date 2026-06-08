# Miryoku-on-QMK Recovery — Research & Options

_Author: investigation session, 2026-05-20_

## TL;DR

- Your `miryoku` branch broke because you **merged mainline `qmk/master` into the
  manna-harbour Miryoku fork**. Mainline QMK **deleted in-tree user keymaps on
  2023-11-27** (PR #22544, commit `1ed03f498f`), so the merge deleted the whole
  `users/manna-harbour_miryoku/` engine (9 files / 933 lines). Symptom: firmware
  no longer builds.
- Nothing is lost. `origin/miryoku` (Dec 2024) is your last known-good state and
  is **already "latest Miryoku + your cosmotyl keyboard + your features"** (only
  1 trivial workflow commit behind the upstream fork, plus 21 of your own commits).
- **"Latest QMK + latest Miryoku-fork" is not cleanly achievable** (the fork is
  frozen at ~Nov 2023 QMK). BUT carrying the Miryoku *userspace* yourself on top
  of current QMK is the intended modern path and the porting gap is **small and
  mostly backward-compatible** — see "Porting checklist" below. Your skepticism
  was right: you are not actually forced onto a 3-year-old QMK.

## Why user keymaps were removed (PR #22544, by zvecr)

Not Miryoku-specific — QMK removed **all** in-tree user keymaps/userspaces to
**reduce maintenance burden and CI build time**, and replaced them with
**External QMK Userspace**: build your keymaps against current mainline QMK
without forking/modifying QMK itself. (Same rationale moved all VIA keymaps to a
VIA-team userspace repo.)

## What people actually do now (community spectrum)

1. **Easiest:** build straight from the frozen manna-harbour fork → stuck at ~Nov
   2023 QMK. Many casual users do this.
2. **Stay current via External Userspace:** carry `users/manna-harbour_miryoku` +
   your keymap in your own repo, build against latest mainline. Works only if your
   keyboard is already in mainline QMK. Reference: drashna keeps a working
   Miryoku-on-current-QMK (`drashna/qmk_userspace@miryoku`, maintained to 2026).
3. **Custom keyboard (your case):** External Userspace can't host a keyboard
   definition, so you keep a **thin fork of current QMK** holding the cosmotyl
   definition + adapted Miryoku userspace + keymap, and build in-tree. This keeps
   you on latest QMK with modest upkeep.

## Porting checklist: Nov-2023 → current QMK (what we'd actually need)

| Item | Status / effort |
|------|-----------------|
| `key_overrides` signature (drop `**`/`NULL`) | **Already done** in `miryoku-merge-master` |
| Remove `IGNORE_MOD_TAP_INTERRUPT` (now default) | **Already done** in `miryoku-merge-master` |
| Combos: manual `COMBO_COUNT` → auto `COMBO_LENGTH` | Small mechanical change |
| `RGB`/`HSV` structs | **No change** — still aliased in current QMK |
| `RGB_*` keycodes → `RM_*`/`UG_*` | Still aliased; rename optional/eventual |
| RGB-matrix layer colouring C code | Uses stable `rgb_matrix_*` API → likely compiles as-is |
| Encoder | Already on `ENCODER_MAP_ENABLE`; legacy `encoder_update_user` is EOL Aug 2025 — migrate only if used |
| cosmotyl → data-driven `keyboard.json` | Partly auto-generated already (local `miryoku` branch has one) |
| `split.soft_serial_pin` → `split.serial.pin` | Only if used (RP2040 vendor serial) |
| Legacy keycode removals (#23407) | Spot-fix any in the keymap |

Conclusion: Option B is a **bounded, mostly pre-solved** task, not an open-ended
project.

## Established facts (from this repo)

| Ref | Date | Meaning |
|-----|------|---------|
| `qmk/master` (mainline) | 2026-05 | Latest official QMK. No Miryoku userspace. |
| `miryoku_qmk/miryoku` (fork) | tip 2025-02-28 | "Latest Miryoku". 5,152 commits behind mainline. QMK base ≈ Nov 2023. |
| `origin/miryoku` (your fork) | 2024-12-23 | manna-harbour base + 21 custom commits. Last known-good. Says "it's working". |
| `miryoku-merge-master` | 2025-01-16 | Your earlier migration attempt: full userspace adapted for modern-ish QMK + repeat-key/email + rgb-debug cleanup. |
| `miryoku` (local, broken) | 2025-10-28 | The bad merge. Userspace gutted. Has uncommitted WIP restoring the OLD (un-adapted) userspace files. |

Hardware: `cosmotyl_3x5_5` = **RP2040**, WS2812 (vendor), rotary encoder, PMW3389
trackball (disabled). RP2040 is fully supported on Nov-2023 QMK → no hardware
reason to need newer QMK.

## Why the two goals conflict

QMK removed in-tree userspaces (2023-11-27). manna-harbour's fork therefore
**cannot merge QMK past that point** without re-triggering the same deletion, so
the fork is effectively pinned to a ~Nov 2023 QMK. Its Feb-2025 commits are
workflow/layout housekeeping, not QMK updates. Result: "latest Miryoku" == "a
Nov-2023-era QMK."

## Officially recommended procedures (manna-harbour Discussion #287)

1. **Build from the `miryoku` branch directly** — the supported method. Use the
   fork as-is; newer QMK not required/possible.
2. **`user-keymaps-still-present`** — manna-harbour published the last QMK commit
   before userspace removal as a branch (`manna-harbour/qmk_firmware`), usable as
   a substitute for mainline `master`. Same ~Nov 2023 ceiling.
3. **Manual copy into modern QMK** — copy `users/manna-harbour_miryoku` + your
   keyboard/keymap into a modern QMK clone. Requires porting ~2 yrs of API
   changes yourself (`IGNORE_MOD_TAP_INTERRUPT` removed, `key_overrides`
   signature change, data-driven config, etc.). No maintained clean drop-in exists.
4. **External QMK Userspace (planned future, not yet official for Miryoku)** —
   keep keymaps in your own repo, build against mainline QMK. POC:
   `drashna/qmk_userspace@miryoku` (maintained to Mar 2026, builds miryoku
   keymaps on modern QMK) — but "unsupported, won't be updated", and it folds
   Miryoku into drashna's personal `users/drashna`, not a clean
   `manna-harbour_miryoku`.

## The catch for YOUR setup

`cosmotyl_3x5_5` is a **custom keyboard not in mainline QMK**. External Userspace
**cannot host custom keyboard definitions** — only keymaps for existing keyboards
plus `users/`. Per qmk_userspace README: _"You must still fork the main QMK
repository if writing firmware for a new keyboard."_ So path #4 does not by itself
solve your case; you'd still need a QMK fork for the cosmotyl definition.

## Realistic options

### Option A — Supported, low effort (recommended to just get working)
Use the manna-harbour fork base = your `origin/miryoku` (already fork + cosmotyl +
your RGB/encoder work). QMK ≈ Nov 2023. Lowest risk, zero ongoing maintenance.
Optionally cherry-pick the 2 newer features from `miryoku-merge-master`
(repeat-key/email, rgb-debug cleanup). Build-verify, flash.

### Option B — Latest QMK, self-maintained (matches stated ideal, high effort)
Fork latest QMK; add the cosmotyl keyboard (data-driven `keyboard.json`); port
`manna-harbour_miryoku` to modern QMK (using drashna's adapted version +
`miryoku-merge-master` fixes as references); iterate build-fixes. You become the
maintainer of Miryoku-on-modern-QMK. Only worth it for a concrete need from
recent QMK (none identified yet for RP2040).

### Option B-variant — latest QMK fork (for cosmotyl) + external userspace (for keymap)
Two repos: a thin QMK fork holding only the cosmotyl definition, and an external
userspace holding miryoku + keymap, built against mainline. Adds CI-via-Actions
but more moving parts. For a single keyboard, plain Option B is simpler.

## Recommendation (revised after porting analysis)

The porting gap turned out small and mostly pre-solved, so **Option B (latest QMK,
single thin fork) is now reasonable and achievable**, not an open-ended project.
Recommended approach for the custom-keyboard case:

- One fork of **current** QMK containing: the cosmotyl keyboard (data-driven
  `keyboard.json`), `users/manna-harbour_miryoku` adapted via the checklist above
  (reuse the fixes already in `miryoku-merge-master`), and the keymap.
- Build-verify with `qmk compile`, iterate the short fix list, flash.
- Skip the External-Userspace 2-repo split unless you specifically want GitHub
  Actions CI — for a single custom keyboard a single fork is simpler.

**Option A** remains the zero-effort fallback if you'd rather just get working
immediately on the frozen base.

## Sources
- manna-harbour/miryoku Discussion #287 (Removal of user keymaps from QMK)
- QMK: External QMK Userspace — docs.qmk.fm/newbs_external_userspace
- qmk/qmk_userspace README ("must still fork … for a new keyboard")
- drashna/qmk_userspace @ miryoku (external-userspace POC)
- QMK PR #22544 / commit 1ed03f498f (Remove userspace keymaps, 2023-11-27)
