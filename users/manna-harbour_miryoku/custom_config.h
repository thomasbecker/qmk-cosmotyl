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
// without waiting out the tapping term. Flow Tap is intentionally NOT used: it
// forced mod-taps to taps from press timing alone, eating intentional fast mods.
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
