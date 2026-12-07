#include "AudioSystem.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>

namespace ninja_lirux
{
	namespace
	{
		// Long enough to swell in with the ending artwork's fade, quiet enough
		// to sit under the interface just like the ambient loop does.
		constexpr float EndingSongVolume = 46.f;
		constexpr float EndingSongFadeTime = 1.9f;

		float hashNoise(std::size_t index)
		{
			std::uint32_t x = static_cast<std::uint32_t>(index * 747796405u + 2891336453u);
			x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u;
			x = (x >> 22u) ^ x;
			return (static_cast<float>(x & 0xFFFFu) / 32767.5f) - 1.f;
		}
	}

	void AudioSystem::initialize()
	{
		for (std::size_t i = 0; i < static_cast<std::size_t>(SoundEffect::Count); ++i)
		{
			generateProceduralSfx(static_cast<SoundEffect>(i));
		}

		const std::array<const char*, 4> slashPaths{{
			"audio\\slash-audio.mp3",
			"Ninja Lirux 1.0\\audio\\slash-audio.mp3",
			"..\\..\\audio\\slash-audio.mp3",
			"..\\audio\\slash-audio.mp3"
		}};
		if (!loadExternalSfx(SoundEffect::Slash, slashPaths))
		{
			std::cerr << "Unable to load audio\\slash-audio.mp3; using synthesized slash.\n";
		}

		const std::array<const char*, 4> jumpPaths{{
			"audio\\jump-audio.mp3",
			"Ninja Lirux 1.0\\audio\\jump-audio.mp3",
			"..\\..\\audio\\jump-audio.mp3",
			"..\\audio\\jump-audio.mp3"
		}};
		if (!loadExternalSfx(SoundEffect::Jump, jumpPaths))
		{
			std::cerr << "Unable to load audio\\jump-audio.mp3; using synthesized jump.\n";
		}

		generateMusicLoop();
	}

	bool AudioSystem::loadExternalSfx(SoundEffect effect, const std::array<const char*, 4>& paths)
	{
		auto buf = std::make_unique<sf::SoundBuffer>();
		for (const char* path : paths)
		{
			if (buf->loadFromFile(path))
			{
				buffers[static_cast<std::size_t>(effect)] = std::move(buf);
				return true;
			}
		}
		return false;
	}

	void AudioSystem::generateProceduralSfx(SoundEffect effect)
	{
		constexpr unsigned sampleRate = 22050;
		const std::vector<sf::SoundChannel> mono{{sf::SoundChannel::Mono}};

		float duration = 0.20f;
		switch (effect)
		{
		case SoundEffect::BowShot: duration = 0.19f; break;
		case SoundEffect::Shuriken: duration = 0.16f; break;
		case SoundEffect::Shield: duration = 0.24f; break;
		case SoundEffect::Parry: duration = 0.36f; break;
		case SoundEffect::Hit: duration = 0.24f; break;
		case SoundEffect::EnemyHit: duration = 0.14f; break;
		case SoundEffect::Coin: duration = 0.22f; break;
		case SoundEffect::Dash: duration = 0.18f; break;
		case SoundEffect::Pickup: duration = 0.32f; break;
		case SoundEffect::BossWarn: duration = 0.72f; break;
		case SoundEffect::Victory: duration = 0.95f; break;
		case SoundEffect::Ultimate: duration = 0.85f; break;
		default: duration = 0.18f; break;
		}

		const std::size_t count = static_cast<std::size_t>(sampleRate * duration);
		std::vector<std::int16_t> samples(count);
		float prevNoise = 0.f;

		for (std::size_t i = 0; i < count; ++i)
		{
			const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
			const float p = static_cast<float>(i) / static_cast<float>(count);
			const float n = hashNoise(i);
			prevNoise = prevNoise * 0.72f + n * 0.28f;
			float sample = 0.f;

			switch (effect)
			{
			case SoundEffect::Jump:
			{
				const float freq = 220.f + p * 340.f;
				const float env = (1.f - p) * (1.f - p);
				sample = std::sin(6.2831853f * freq * t) * env * 0.35f;
				break;
			}
			case SoundEffect::Slash:
			{
				const float freq = 520.f * (1.f - p * 0.65f);
				const float env = std::pow(1.f - p, 1.8f);
				sample = (0.55f * prevNoise + 0.45f * std::sin(6.2831853f * freq * t)) * env * 0.42f;
				break;
			}
			case SoundEffect::BowShot:
			{
				// Taut bowstring twang + high arrow whistle
				const float twang = std::sin(6.2831853f * (290.f - p * 120.f) * t) * std::exp(-p * 7.f);
				const float whistle = (prevNoise * 0.5f + std::sin(6.2831853f * (1180.f - p * 540.f) * t) * 0.3f) * std::pow(1.f - p, 1.8f);
				sample = (twang * 0.45f + whistle * 0.55f) * 0.44f;
				break;
			}
			case SoundEffect::Shuriken:
			{
				const float freq = 920.f - p * 460.f;
				const float env = std::pow(1.f - p, 1.7f);
				sample = (0.35f * prevNoise + 0.65f * std::sin(6.2831853f * freq * t)) * env * 0.32f;
				break;
			}
			case SoundEffect::Shield:
			{
				const float freq = 320.f + std::sin(t * 28.f) * 35.f;
				const float env = std::sin(p * Pi) * 0.4f;
				sample = (std::sin(6.2831853f * freq * t) + 0.35f * std::sin(6.2831853f * freq * 1.5f * t)) * env;
				break;
			}
			case SoundEffect::Parry:
			{
				const float env = std::pow(1.f - p, 1.4f);
				const float ring = std::sin(6.2831853f * 1320.f * t) + 0.7f * std::sin(6.2831853f * 1980.f * t) + 0.4f * std::sin(6.2831853f * 2760.f * t);
				const float impact = (p < 0.08f ? n * 0.5f : 0.f);
				sample = (ring * 0.28f + impact) * env;
				break;
			}
			case SoundEffect::Hit:
			{
				const float freq = 150.f * (1.f - p * 0.65f);
				const float env = std::pow(1.f - p, 1.6f);
				sample = (std::sin(6.2831853f * freq * t) * 0.65f + prevNoise * 0.45f) * env * 0.52f;
				break;
			}
			case SoundEffect::EnemyHit:
			{
				const float freq = 260.f * (1.f - p * 0.55f);
				const float env = std::pow(1.f - p, 1.9f);
				sample = (std::sin(6.2831853f * freq * t) * 0.55f + prevNoise * 0.5f) * env * 0.42f;
				break;
			}
			case SoundEffect::Coin:
			{
				const float freq = p < 0.38f ? 987.77f : 1318.51f;
				const float env = std::pow(1.f - p, 1.5f);
				sample = (std::sin(6.2831853f * freq * t) + 0.25f * std::sin(6.2831853f * freq * 2.f * t)) * env * 0.26f;
				break;
			}
			case SoundEffect::Dash:
			{
				const float env = std::sin(p * Pi) * (1.f - p * 0.4f);
				sample = (prevNoise * 0.75f + std::sin(6.2831853f * (380.f - p * 220.f) * t) * 0.25f) * env * 0.42f;
				break;
			}
			case SoundEffect::Pickup:
			{
				const float freq = p < 0.33f ? 523.25f : (p < 0.66f ? 659.25f : 783.99f);
				const float env = std::pow(1.f - p, 1.2f);
				sample = (std::sin(6.2831853f * freq * t) + 0.3f * std::sin(6.2831853f * freq * 2.f * t)) * env * 0.28f;
				break;
			}
			case SoundEffect::BossWarn:
			{
				const float freq = 92.f + std::sin(t * 16.f) * 8.f;
				const float gong = std::sin(6.2831853f * 220.f * t) * 0.45f + std::sin(6.2831853f * 330.f * t) * 0.25f;
				const float env = std::pow(1.f - p, 0.85f);
				sample = (std::sin(6.2831853f * freq * t) * 0.55f + gong * 0.5f) * env * 0.45f;
				break;
			}
			case SoundEffect::Victory:
			{
				const std::array<float, 4> notes{{440.f, 523.25f, 659.25f, 880.f}};
				const std::size_t idx = std::min<std::size_t>(3, static_cast<std::size_t>(p * 4.f));
				const float localP = (p * 4.f) - static_cast<float>(idx);
				const float env = std::pow(1.f - localP * 0.65f, 1.3f) * (1.f - p * 0.3f);
				sample = (std::sin(6.2831853f * notes[idx] * t) + 0.3f * std::sin(6.2831853f * notes[idx] * 2.f * t)) * env * 0.30f;
				break;
			}
			case SoundEffect::Ultimate:
			{
				const float sweep = 420.f * (1.f - p * 0.8f);
				const float sub = 75.f * (1.f - p * 0.4f);
				const float env = std::pow(1.f - p, 1.15f);
				sample = (std::sin(6.2831853f * sweep * t) * 0.5f + std::sin(6.2831853f * sub * t) * 0.5f + prevNoise * 0.35f) * env * 0.5f;
				break;
			}
			default:
				break;
			}

			samples[i] = static_cast<std::int16_t>(std::clamp(sample, -1.f, 1.f) * 32767.f);
		}

		auto buf = std::make_unique<sf::SoundBuffer>();
		if (buf->loadFromSamples(samples.data(), samples.size(), 1, sampleRate, mono))
		{
			buffers[static_cast<std::size_t>(effect)] = std::move(buf);
		}
	}

	void AudioSystem::generateMusicLoop()
	{
		// 16-second pentatonic shinobi ambient loop (A minor pentatonic: A3, C4, D4, E4, G4, A4, C5, E5)
		constexpr unsigned sampleRate = 22050;
		constexpr float loopDuration = 16.f;
		constexpr std::size_t sampleCount = static_cast<std::size_t>(sampleRate * loopDuration);
		const std::vector<sf::SoundChannel> mono{{sf::SoundChannel::Mono}};

		constexpr std::array<float, 32> melody{{
			440.00f, 0.f, 523.25f, 587.33f, 659.25f, 0.f, 523.25f, 440.00f,
			392.00f, 0.f, 440.00f, 523.25f, 440.00f, 0.f, 329.63f, 0.f,
			440.00f, 523.25f, 659.25f, 0.f, 783.99f, 659.25f, 523.25f, 587.33f,
			659.25f, 0.f, 587.33f, 523.25f, 440.00f, 0.f, 392.00f, 0.f
		}};
		constexpr std::array<float, 8> bassNotes{{110.f, 110.f, 98.f, 110.f, 130.81f, 146.83f, 164.81f, 110.f}};

		std::vector<std::int16_t> samples(sampleCount);
		for (std::size_t i = 0; i < sampleCount; ++i)
		{
			const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
			const float stepFloat = t * 2.f; // 0.5s per step (120 BPM eighth-feel)
			const std::size_t stepIdx = static_cast<std::size_t>(stepFloat) % melody.size();
			const float stepLocal = stepFloat - std::floor(stepFloat);

			// Plucked koto-like lead
			float lead = 0.f;
			const float noteFreq = melody[stepIdx];
			if (noteFreq > 0.f)
			{
				const float pluckEnv = std::exp(-stepLocal * 5.2f) * std::min(1.f, stepLocal * 40.f);
				lead = (std::sin(6.2831853f * noteFreq * t) +
					0.45f * std::sin(6.2831853f * noteFreq * 2.f * t) * std::exp(-stepLocal * 8.f) +
					0.20f * std::sin(6.2831853f * noteFreq * 3.f * t) * std::exp(-stepLocal * 11.f)) * pluckEnv * 0.14f;
			}

			// Warm bass drone changing every 2 seconds
			const std::size_t bassIdx = static_cast<std::size_t>(t * 0.5f) % bassNotes.size();
			const float bassFreq = bassNotes[bassIdx];
			const float pad = (std::sin(6.2831853f * bassFreq * t) * 0.65f +
				std::sin(6.2831853f * bassFreq * 1.5f * t) * 0.25f) * 0.11f;

			// Soft taiko drum pulse every 1.0s & 1.5s
			const float beatLocal = std::fmod(t, 1.f);
			const float drumEnv = std::exp(-beatLocal * 14.f);
			const float drumFreq = 88.f * (1.f - std::min(1.f, beatLocal * 4.f) * 0.55f);
			const float drum = std::sin(6.2831853f * drumFreq * beatLocal) * drumEnv * 0.12f;

			// Seamless boundary fade
			const float loopFade = std::min(1.f, std::min(t * 6.f, (loopDuration - t) * 6.f));
			const float mixed = (lead + pad + drum) * loopFade;
			samples[i] = static_cast<std::int16_t>(std::clamp(mixed, -1.f, 1.f) * 32767.f);
		}

		musicBuffer = std::make_unique<sf::SoundBuffer>();
		if (musicBuffer->loadFromSamples(samples.data(), samples.size(), 1, sampleRate, mono))
		{
			musicSound = std::make_unique<sf::Sound>(*musicBuffer);
			musicSound->setLooping(true);
			musicSound->setVolume(musicEnabled ? 22.f : 0.f);
			musicSound->play();
		}
	}

	void AudioSystem::play(SoundEffect effect, float pitch, float volumeScale)
	{
		if (!sfxEnabled) return;
		const auto idx = static_cast<std::size_t>(effect);
		if (idx >= buffers.size() || !buffers[idx]) return;

		if (voicePool.size() < VoicePoolSize)
		{
			auto voice = std::make_unique<sf::Sound>(*buffers[idx]);
			voice->setPitch(pitch);
			voice->setVolume(55.f * volumeScale);
			voice->play();
			voicePool.push_back(std::move(voice));
			return;
		}

		// Reuse stopped voice or oldest rotating voice
		for (auto& v : voicePool)
		{
			if (v->getStatus() == sf::Sound::Status::Stopped)
			{
				v->setBuffer(*buffers[idx]);
				v->setPitch(pitch);
				v->setVolume(55.f * volumeScale);
				v->play();
				return;
			}
		}

		auto& voice = voicePool[nextVoice];
		nextVoice = (nextVoice + 1) % voicePool.size();
		voice->stop();
		voice->setBuffer(*buffers[idx]);
		voice->setPitch(pitch);
		voice->setVolume(55.f * volumeScale);
		voice->play();
	}

	void AudioSystem::playEndingSong()
	{
		if (endingSong)
		{
			endingSong->stop();
			endingSong.reset();
		}
		endingSongFade = 0.f;

		const std::array<const char*, 4> paths{{
			"audio\\ending-song.mp3",
			"Ninja Lirux 1.0\\audio\\ending-song.mp3",
			"..\\..\\audio\\ending-song.mp3",
			"..\\audio\\ending-song.mp3"
		}};

		auto song = std::make_unique<sf::Music>();
		bool opened = false;
		for (const char* path : paths)
		{
			if (song->openFromFile(path))
			{
				opened = true;
				break;
			}
		}

		if (!opened)
		{
			std::cerr << "Unable to load audio\\ending-song.mp3; the ending plays without its song.\n";
			return;
		}

		song->setLooping(true);
		song->setVolume(0.f);
		song->play();
		endingSong = std::move(song);

		// Silence the shinobi ambient loop so only the song carries the ending.
		if (musicSound) musicSound->setVolume(0.f);
	}

	void AudioSystem::updateEndingSong(float dt)
	{
		if (!endingSong) return;
		endingSongFade = std::min(EndingSongFadeTime, endingSongFade + dt);
		endingSong->setVolume(endingSongVolume());
	}

	void AudioSystem::stopEndingSong()
	{
		if (endingSong)
		{
			endingSong->stop();
			endingSong.reset();
		}
		endingSongFade = 0.f;
		if (musicSound)
		{
			musicSound->setVolume(musicEnabled ? (bossIntensity ? 28.f : 22.f) : 0.f);
		}
	}

	bool AudioSystem::isEndingSongActive() const
	{
		return endingSong && endingSong->getStatus() == sf::Music::Status::Playing;
	}

	float AudioSystem::endingSongVolume() const
	{
		if (!musicEnabled) return 0.f;
		const float p = std::clamp(endingSongFade / EndingSongFadeTime, 0.f, 1.f);
		const float eased = p * p * (3.f - 2.f * p);
		return EndingSongVolume * eased;
	}

	void AudioSystem::setSfxEnabled(bool enabled)
	{
		sfxEnabled = enabled;
	}

	void AudioSystem::setMusicEnabled(bool enabled)
	{
		musicEnabled = enabled;
		if (musicSound && !endingSong)
		{
			musicSound->setVolume(musicEnabled ? (bossIntensity ? 28.f : 22.f) : 0.f);
		}
		if (endingSong)
		{
			endingSong->setVolume(endingSongVolume());
		}
	}

	void AudioSystem::setBossIntensity(bool bossActive)
	{
		if (bossIntensity == bossActive) return;
		bossIntensity = bossActive;
		if (musicSound)
		{
			musicSound->setPitch(bossIntensity ? 1.07f : 1.0f);
			musicSound->setVolume(musicEnabled ? (bossIntensity ? 28.f : 22.f) : 0.f);
		}
	}
}
