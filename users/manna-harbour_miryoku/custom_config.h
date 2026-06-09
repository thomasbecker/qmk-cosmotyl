// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#pragma once
#define MIRYOKU_CLIPBOARD_MAC
#define MIRYOKU_ALPHAS = COLEMAKDHK

// Tap-hold tuning. Chordal Hold (handedness map in the cosmotyl keymap.c)
// settles SAME-hand chords as taps, stopping home-row-mod misfires on fast
// rolls. Permissive Hold fires an opposite-hand mod as soon as another key is
// tapped and released during the hold (release the letter before the mod), so
// intentional mods (capitals, umlauts via ALT dead keys, shortcuts) are fast
// without waiting out the tapping term. Flow Tap covers the remaining gap: an
// HRM pressed within FLOW_TAP_TERM of the previous letter settles as a tap,
// killing the opposite-hand mid-typing misfires Chordal Hold can't (it only
// covers same-hand). Unscoped Flow Tap ate intentional mid-flow mods (mid-word
// capitals, ALT umlauts: I->ti, ?->t/), so it's scoped to CTRL/GUI via
// get_flow_tap_term() in the cosmotyl keymap.c (Shift T/N and ALT R/I exempt).
// See docs/ai/cosmotyl-miryoku-tap-hold.md.
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
#define FLOW_TAP_TERM 150
