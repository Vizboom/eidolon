// Combat sounds made from tones and filtered noise, so there are no audio files to load. No Unreal types.
#pragma once

#include "EidolonCore.h"

namespace Eidolon
{
	enum class ESound { Whoosh, HeavyWhoosh, Hit, Crunch, Finisher, Kick, Rush, Whirl, Ready, Combo, Hurt, Warn, Slain, Step, Gather, Blaze, Shatter, Rift, Toll, Splat, Rustle, Bark, Growl, Yelp, Count };
	const int SoundRate = 44100;
	/** 16-bit mono samples. Each call varies a little, so repeats do not sound mechanical. */
	std::vector<short> MakeSound(ESound Sound, Rng& Random);
}
