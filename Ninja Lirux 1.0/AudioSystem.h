#pragma once

#include "GameTypes.h"
#include <SFML/Audio.hpp>
#include <array>
#include <memory>
#include <vector>

namespace ninja_lirux
{
	class AudioSystem
	{
	public:
		void initialize();
		void play(SoundEffect effect, float pitch = 1.f, float volumeScale = 1.f);
		void setSfxEnabled(bool enabled);
		void setMusicEnabled(bool enabled);
		void setBossIntensity(bool bossActive);
		bool isSfxEnabled() const { return sfxEnabled; }
		bool isMusicEnabled() const { return musicEnabled; }

		// The princess's song streams from audio\ending-song.mp3 while the
		// ending artwork is on screen. The ambient loop steps aside for it.
		void playEndingSong();
		void updateEndingSong(float dt);
		void stopEndingSong();
		bool isEndingSongActive() const;

	private:
		void generateProceduralSfx(SoundEffect effect);
		void generateMusicLoop();
		bool loadExternalSfx(SoundEffect effect, const std::array<const char*, 4>& paths);
		float endingSongVolume() const;

		static constexpr std::size_t VoicePoolSize = 24;
		std::array<std::unique_ptr<sf::SoundBuffer>, static_cast<std::size_t>(SoundEffect::Count)> buffers{};
		std::vector<std::unique_ptr<sf::Sound>> voicePool;
		std::size_t nextVoice = 0;
		std::unique_ptr<sf::SoundBuffer> musicBuffer;
		std::unique_ptr<sf::Sound> musicSound;
		std::unique_ptr<sf::Music> endingSong;
		float endingSongFade = 0.f;
		bool sfxEnabled = true;
		bool musicEnabled = true;
		bool bossIntensity = false;
	};
}
