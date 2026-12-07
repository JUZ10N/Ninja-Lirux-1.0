#pragma once

#include "GameTypes.h"
#include <random>
#include <vector>

namespace ninja_lirux
{
	struct LevelData
	{
		std::vector<Platform> platforms;
		std::vector<sf::FloatRect> groundGaps;
		std::vector<CollectibleCoin> coins;
		std::vector<Pickup> pickups;
		std::vector<Checkpoint> checkpoints;
		std::vector<Hazard> hazards;
		std::vector<Prop> props;
		std::vector<Enemy> enemies;
		std::vector<WeatherParticle> weather;
	};

	class LevelBuilder
	{
	public:
		static LevelData build(int tier, GameMode mode, std::mt19937& rng);
		static LevelData buildEndlessArena(std::mt19937& rng);
		static std::vector<Enemy> spawnEndlessWave(int wave, std::mt19937& rng);
	};
}
