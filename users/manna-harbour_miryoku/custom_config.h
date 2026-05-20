// Copyright 2019 Manna Harbour
// https://github.com/manna-harbour/miryoku

// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 2 of the License, or (at your option) any later version. This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with this program. If not, see <http://www.gnu.org/licenses/>.

#pragma once
#define MIRYOKU_CLIPBOARD_MAC
#define MIRYOKU_ALPHAS = COLEMAKDHK

// Tap-hold speed tuning (handedness map + flow-tap exclusions live in the
// cosmotyl keymap.c). Flow Tap forces a tap when a key follows another quickly;
// Chordal Hold settles same-hand chords as taps; Permissive Hold lets an
// opposite-hand nested press trigger the hold without waiting the full term.
#define FLOW_TAP_TERM 150
#define CHORDAL_HOLD
#define PERMISSIVE_HOLD
