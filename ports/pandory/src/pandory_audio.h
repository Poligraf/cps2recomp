// SPDX-License-Identifier: GPL-3.0-only
// The Pandory DX's sound device (compat/sdl3on2.cpp): how many times it asked for sound and some was not there
// yet (the rest of that buffer played as silence: a click). The frontend keeps more than a buffer's worth waiting
// so that this stays at 0, and its profile line reports it.
#pragma once

int PandoryAudioShortfalls(); // (since the start)
