#include "EidolonSound.h"

#include <algorithm>
#include <cmath>

namespace Eidolon
{
	namespace
	{
		const float TwoPi = 6.2831853f;
		enum class EWave { Sine, Triangle, Square };

		struct Mixer
		{
			Rng& Random;
			float Pitch;
			std::vector<float> Out;

			float* Room(float At, float Length, size_t& Count)
			{
				const size_t First = static_cast<size_t>(At * SoundRate);
				Count = static_cast<size_t>(Length * SoundRate);
				if (Out.size() < First + Count) Out.resize(First + Count, 0.f);
				return Out.data() + First;
			}
			/** Quick attack, then a fall to nothing. */
			static float Envelope(float K, float T, float Attack) { return std::min(1.f, T / Attack) * std::pow(0.002f, K) * std::min(1.f, (1.f - K) * 12.f); }
			void Tone(float From, float To, float Length, float Volume, EWave Wave = EWave::Sine, float At = 0.f, float Attack = 0.003f)
			{
				size_t Count; float* S = Room(At, Length, Count); float Phase = 0;
				for (size_t i = 0; i < Count; ++i)
				{
					const float K = static_cast<float>(i) / static_cast<float>(Count), T = K * Length;
					Phase += From * Pitch * std::pow(To / From, K) / SoundRate; Phase -= std::floor(Phase);
					const float V = Wave == EWave::Sine ? std::sin(Phase * TwoPi) : Wave == EWave::Triangle ? 4.f * std::fabs(Phase - 0.5f) - 1.f : Phase < 0.5f ? 0.6f : -0.6f;
					S[i] += V * Volume * Envelope(K, T, Attack);
				}
			}
			/** Noise through a band-pass filter that slides from one pitch to another. */
			void Noise(float From, float To, float Length, float Volume, float Q = 1.f, float At = 0.f, float Attack = 0.002f)
			{
				size_t Count; float* S = Room(At, Length, Count); float X1 = 0, X2 = 0, Y1 = 0, Y2 = 0;
				for (size_t i = 0; i < Count; ++i)
				{
					const float K = static_cast<float>(i) / static_cast<float>(Count), W = TwoPi * std::min(18000.f, From * Pitch * std::pow(To / From, K)) / SoundRate;
					const float Alpha = std::sin(W) / (2.f * Q), X = Random.Next() * 2.f - 1.f, Y = (Alpha * X - Alpha * X2 + 2.f * std::cos(W) * Y1 - (1.f - Alpha) * Y2) / (1.f + Alpha);
					X2 = X1; X1 = X; Y2 = Y1; Y1 = Y;
					S[i] += Y * Volume * Envelope(K, K * Length, Attack);
				}
			}
			/** Struck metal: a handful of tones that do not quite agree. */
			void Ring(float Base, float Length, float Volume, float At = 0.f)
			{
				const float Part[] = {1.f, 1.51f, 2.13f, 2.76f, 3.98f};
				for (int i = 0; i < 5; ++i) Tone(Base * Part[i], Base * Part[i] * 0.995f, Length / (1.f + static_cast<float>(i) * 0.35f), Volume / (1.f + static_cast<float>(i) * 0.6f), EWave::Sine, At);
			}
		};
	}

	std::vector<short> MakeSound(ESound Sound, Rng& Random)
	{
		Mixer M{Random, 0.93f + Random.Next() * 0.14f, {}};
		switch (Sound)
		{
		case ESound::Whoosh: M.Noise(700, 2300, 0.18f, 0.5f, 1.1f, 0, 0.05f); break;
		case ESound::HeavyWhoosh: M.Noise(260, 1300, 0.3f, 1.f, 0.9f, 0, 0.09f); M.Noise(1500, 500, 0.2f, 0.25f, 1, 0.08f, 0.03f); break;
		case ESound::Hit: M.Noise(2400, 500, 0.12f, 0.6f); M.Tone(150, 60, 0.12f, 0.35f, EWave::Triangle); break;
		case ESound::Crunch:
			M.Noise(4500, 2500, 0.04f, 0.7f); M.Noise(1500, 200, 0.24f, 1.f, 0.7f); M.Tone(120, 36, 0.32f, 0.75f, EWave::Triangle); M.Ring(1250, 0.28f, 0.07f); break;
		case ESound::Finisher:
			M.Noise(5000, 2500, 0.05f, 0.9f); M.Noise(1800, 140, 0.4f, 1.2f, 0.6f); M.Tone(110, 28, 0.6f, 0.95f, EWave::Triangle); M.Tone(56, 26, 0.7f, 0.6f); M.Ring(940, 0.7f, 0.12f); M.Noise(500, 120, 0.3f, 0.6f, 0.8f, 0.09f); break;
		case ESound::Kick: M.Noise(3200, 300, 0.18f, 0.9f); M.Tone(260, 70, 0.2f, 0.5f, EWave::Triangle); break;
		case ESound::Rush: M.Noise(220, 1500, 0.45f, 0.9f, 0.8f, 0, 0.2f); M.Tone(60, 95, 0.4f, 0.3f, EWave::Triangle, 0, 0.1f); break;
		case ESound::Whirl: M.Noise(320, 1500, 0.24f, 0.9f, 1, 0, 0.08f); M.Noise(400, 1900, 0.26f, 0.9f, 1, 0.15f, 0.08f); break;
		case ESound::Ready: M.Tone(988, 988, 0.22f, 0.12f, EWave::Triangle); M.Tone(1480, 1480, 0.3f, 0.09f, EWave::Sine, 0.05f); break;
		case ESound::Combo: M.Ring(1480, 0.5f, 0.12f); M.Tone(740, 1110, 0.25f, 0.12f, EWave::Triangle); break;
		case ESound::Hurt: M.Noise(900, 160, 0.2f, 0.9f, 0.7f); M.Tone(95, 40, 0.24f, 0.7f, EWave::Triangle); break;
		case ESound::Warn: M.Tone(330, 325, 0.25f, 0.2f, EWave::Triangle); M.Tone(247, 240, 0.4f, 0.22f, EWave::Triangle, 0.18f); break;
		case ESound::Slain: M.Tone(70, 24, 1.1f, 0.9f); M.Noise(400, 80, 0.7f, 0.8f, 0.7f); M.Tone(294, 294, 1.1f, 0.12f, EWave::Triangle, 0.2f, 0.02f); M.Tone(440, 440, 1.2f, 0.1f, EWave::Triangle, 0.32f, 0.02f); M.Tone(587, 587, 1.3f, 0.1f, EWave::Triangle, 0.44f, 0.02f); break;
		case ESound::Step: default: M.Noise(380, 140, 0.08f, 0.45f, 0.8f); break;
		}
		std::vector<short> Samples(M.Out.size());
		for (size_t i = 0; i < Samples.size(); ++i) Samples[i] = static_cast<short>(std::tanh(M.Out[i] * 1.3f) * 30000.f);
		return Samples;
	}
}
