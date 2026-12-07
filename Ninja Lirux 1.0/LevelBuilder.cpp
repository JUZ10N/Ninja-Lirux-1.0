#include "LevelBuilder.h"
#include <algorithm>
#include <limits>

namespace ninja_lirux
{
	namespace
	{
		std::pair<float, float> groundSpanForX(const std::vector<Platform>& platforms, float x)
		{
			for (const auto& plat : platforms)
			{
				if (!plat.isGround) continue;
				if (x >= plat.bounds.position.x && x <= plat.bounds.position.x + plat.bounds.size.x)
				{
					return {plat.bounds.position.x + 28.f, plat.bounds.position.x + plat.bounds.size.x - 28.f};
				}
			}
			return {90.f, WorldWidth - 160.f};
		}

		float safeGroundX(const std::vector<Platform>& platforms, float preferredX)
		{
			float nearestX = 140.f;
			float nearestDist = std::numeric_limits<float>::max();
			for (const auto& plat : platforms)
			{
				if (!plat.isGround) continue;
				if (plat.bounds.size.x < 120.f) continue;
				const float candidate = std::clamp(preferredX, plat.bounds.position.x + 56.f,
					plat.bounds.position.x + plat.bounds.size.x - 56.f);
				const float dist = std::abs(candidate - preferredX);
				if (dist < nearestDist)
				{
					nearestDist = dist;
					nearestX = candidate;
				}
			}
			return nearestX;
		}
	}

	LevelData LevelBuilder::build(int tier, GameMode mode, std::mt19937& rng)
	{
		LevelData data;
		const int clampedTier = std::clamp(tier, 1, 15);
		const bool bossLevel = (clampedTier % 5 == 0);
		const DungeonTheme& theme = Themes[static_cast<std::size_t>(clampedTier - 1)];

		auto randomInt = [&rng](int minVal, int maxVal)
		{
			return std::uniform_int_distribution<int>(minVal, maxVal)(rng);
		};
		auto randomFloat = [&rng](float minVal, float maxVal)
		{
			return std::uniform_real_distribution<float>(minVal, maxVal)(rng);
		};

		// 1. Ground segments with fair gaps (leave clean flat boss arena from x=2280..WorldWidth on boss tiers)
		const int gapCount = std::min(5, 2 + clampedTier / 3);
		const float gapRouteStart = 500.f;
		const float gapRouteEnd = bossLevel ? 2140.f : (WorldWidth - 380.f);
		const float gapSpacing = (gapRouteEnd - gapRouteStart) / static_cast<float>(gapCount);

		float groundStart = 0.f;
		for (int i = 0; i < gapCount; ++i)
		{
			const float center = gapRouteStart + gapSpacing * (static_cast<float>(i) + 0.5f) +
				randomFloat(-gapSpacing * 0.16f, gapSpacing * 0.16f);
			const float gapWidth = static_cast<float>(randomInt(84, 108 + clampedTier * 3));
			const float gapStart = std::max(groundStart + 180.f, center - gapWidth * 0.5f);
			const float gapEnd = gapStart + gapWidth;
			if (gapStart > groundStart)
			{
				Platform g;
				g.bounds = makeRect(groundStart, GroundY, gapStart - groundStart, 160.f);
				g.isGround = true;
				data.platforms.push_back(g);
			}
			data.groundGaps.push_back(makeRect(gapStart, GroundY, gapWidth, 160.f));
			groundStart = gapEnd;
		}
		if (groundStart < WorldWidth)
		{
			Platform g;
			g.bounds = makeRect(groundStart, GroundY, WorldWidth - groundStart, 160.f);
			g.isGround = true;
			data.platforms.push_back(g);
		}

		// 2. One-way floating platforms (mid-height + high bonus route + boss arena platforms)
		const auto makeTint = [&](float brightness) -> sf::Color
		{
			auto ch = [brightness](std::uint8_t c)
			{
				return static_cast<std::uint8_t>(std::clamp(static_cast<int>(static_cast<float>(c) * brightness + 88.f), 90, 255));
			};
			return {ch(theme.skyBottom.r), ch(theme.skyBottom.g), ch(theme.skyBottom.b)};
		};

		const int midPlatformCount = std::min(9, 5 + clampedTier / 2);
		const float midLimit = bossLevel ? 2150.f : (WorldWidth - 360.f);
		const float midSpacing = (midLimit - 320.f) / static_cast<float>(midPlatformCount + 1);
		for (int i = 0; i < midPlatformCount; ++i)
		{
			const float x = 280.f + midSpacing * static_cast<float>(i + 1) + randomFloat(-28.f, 28.f);
			const float y = static_cast<float>(randomInt(495, 558));
			const float width = static_cast<float>(randomInt(135, 215));
			const float height = width * 1408.f / 9808.f;

			Platform p;
			p.bounds = makeRect(x, y, width, height);
			p.origin = {x, y};
			p.oneWay = true;
			p.tint = makeTint(randomFloat(0.88f, 1.15f));
			if (clampedTier >= 4 && i % 3 == 1)
			{
				p.moving = true;
				p.moveRangeX = (i % 2 == 0) ? 45.f : 0.f;
				p.moveRangeY = (i % 2 == 1) ? 24.f : 0.f;
				p.moveSpeed = 1.4f + static_cast<float>(clampedTier) * 0.05f;
				p.phase = randomFloat(0.f, Pi * 2.f);
			}
			data.platforms.push_back(p);

			// Add high-route stepping platform above every other mid platform
			if (i % 2 == 0 && x < midLimit - 240.f)
			{
				const float highW = static_cast<float>(randomInt(120, 175));
				const float highH = highW * 1408.f / 9808.f;
				const float highX = x + randomFloat(30.f, 95.f);
				const float highY = y - static_cast<float>(randomInt(92, 118));
				Platform hp;
				hp.bounds = makeRect(highX, highY, highW, highH);
				hp.origin = {highX, highY};
				hp.oneWay = true;
				hp.tint = makeTint(1.12f);
				data.platforms.push_back(hp);
			}
		}

		if (bossLevel)
		{
			// Two tactical arena platforms for dodging boss dashes/orbs
			for (float ax : {2440.f, 2830.f})
			{
				Platform ap;
				ap.bounds = makeRect(ax, 505.f, 175.f, 175.f * 1408.f / 9808.f);
				ap.origin = {ax, 505.f};
				ap.oneWay = true;
				ap.tint = makeTint(1.15f);
				data.platforms.push_back(ap);
			}
		}

		// 3. Coins placed along platforms and scenic arcs
		for (int i = 0; i < 16; ++i)
		{
			const float x = 250.f + static_cast<float>(i) * 172.f + randomFloat(-15.f, 15.f);
			float y = GroundY - 36.f;
			for (const auto& plat : data.platforms)
			{
				if (!plat.isGround && x >= plat.bounds.position.x + 12.f && x <= plat.bounds.position.x + plat.bounds.size.x - 12.f)
				{
					y = plat.bounds.position.y - 30.f;
					break;
				}
			}
			if (y > GroundY - 40.f)
			{
				const float gx = safeGroundX(data.platforms, x);
				data.coins.push_back({{gx, GroundY - 36.f}, randomFloat(0.f, Pi * 2.f), false, -1.f});
			}
			else
			{
				data.coins.push_back({{x, y}, randomFloat(0.f, Pi * 2.f), false, -1.f});
			}
		}

		// 4. Mid-level Checkpoint Shrine + Pickups
		const float cpX = safeGroundX(data.platforms, bossLevel ? 1950.f : 1580.f);
		data.checkpoints.push_back({{cpX, GroundY}, false});

		// 4b. Walkway dressing from the obstacle sheet: crates, barrels, lanterns,
		// clan banners and cherry trees along the ground route.
		const int propCount = 9 + clampedTier / 3;
		for (int i = 0; i < propCount; ++i)
		{
			const float prefX = 150.f + (WorldWidth - 320.f) * ((static_cast<float>(i) + 0.5f) / static_cast<float>(propCount));
			const float px = safeGroundX(data.platforms, prefX);
			if (std::abs(px - cpX) < 80.f) continue;

			static constexpr PropType kinds[] = {
				PropType::Crate, PropType::Barrel, PropType::StoneLantern, PropType::BannerPost,
				PropType::Pot, PropType::CherryTree, PropType::LanternTower, PropType::TallCrate,
				PropType::CrateBanner, PropType::SpikedFence
			};
			Prop prop;
			prop.position = {px, GroundY + 2.f};
			prop.type = kinds[static_cast<std::size_t>((i * 3 + clampedTier) % 10)];
			data.props.push_back(prop);
		}

		// Place 2-3 tactical pickups (Shuriken pack, Chakra Orb, Heart)
		data.pickups.push_back({{safeGroundX(data.platforms, 1080.f), GroundY - 32.f}, PickupType::ShurikenPack, 0.f, false});
		data.pickups.push_back({{cpX + 44.f, GroundY - 32.f}, PickupType::Heart, 1.4f, false});
		if (clampedTier >= 2)
		{
			// Put a Chakra Orb on one of the higher platforms!
			for (const auto& plat : data.platforms)
			{
				if (!plat.isGround && plat.bounds.position.y < 460.f)
				{
					data.pickups.push_back({{plat.bounds.position.x + plat.bounds.size.x * 0.5f, plat.bounds.position.y - 28.f}, PickupType::ChakraOrb, 2.5f, false});
					break;
				}
			}
		}

		// 5. Hazards placed away from spawn & checkpoint & boss arena center
		const int hazardCount = 2 + (clampedTier - 1) / 2;
		const float hazStart = 340.f;
		const float hazEnd = bossLevel ? 2050.f : (WorldWidth - 460.f);
		const float hazCell = (hazEnd - hazStart) / static_cast<float>(hazardCount);
		for (int i = 0; i < hazardCount; ++i)
		{
			const float rawX = hazStart + static_cast<float>(i) * hazCell + randomFloat(hazCell * 0.25f, hazCell * 0.75f);
			const float safeX = safeGroundX(data.platforms, rawX);
			if (std::abs(safeX - cpX) < 110.f) continue;

			const HazardType type = static_cast<HazardType>((clampedTier - 1 + i) % 3);
			const float width = (type == HazardType::Saw) ? 42.f : 48.f;
			const float height = (type == HazardType::Spikes) ? 28.f : 42.f;
			Hazard h;
			h.type = type;
			h.bounds = makeRect(safeX - width * 0.5f, GroundY - height, width, height);
			h.phase = randomFloat(0.f, Pi * 2.f);
			h.spectral = (clampedTier >= 10);
			if (type == HazardType::Saw)
			{
				// Blades slide along the floor so they read as live machinery.
				h.origin = h.bounds.position;
				h.travel = std::min(46.f, 26.f + static_cast<float>(clampedTier) * 1.6f);
			}
			data.hazards.push_back(h);
		}

		// 5b. Ceiling spike racks, swinging maces and arrow launchers: the trap
		// layer that makes the later dungeon tiers genuinely dangerous.
		const int trapCount = 1 + clampedTier / 3;
		const float trapSpan = hazEnd - hazStart;
		for (int i = 0; i < trapCount; ++i)
		{
			const float prefX = hazStart + 90.f + trapSpan * ((static_cast<float>(i) + 0.5f) / static_cast<float>(trapCount));
			const float tx = safeGroundX(data.platforms, prefX);
			if (std::abs(tx - cpX) < 170.f) continue;

			Hazard trap;
			trap.spectral = (clampedTier >= 10);
			trap.phase = randomFloat(0.f, Pi * 2.f);
			if (i % 3 == 0)
			{
				trap.type = HazardType::CeilingSpikes;
				trap.bounds = makeRect(tx - 60.f, GroundY - 184.f, 120.f, 104.f);
			}
			else if (i % 3 == 1)
			{
				trap.type = HazardType::SwingingMace;
				trap.pivotX = tx;
				trap.pivotY = GroundY - 240.f;
				trap.chainLength = 190.f;
				trap.bounds = makeRect(tx - 26.f, GroundY - 76.f, 52.f, 52.f);
			}
			else
			{
				trap.type = HazardType::ArrowTrap;
				trap.bounds = makeRect(tx - 26.f, GroundY - 78.f, 52.f, 78.f);
				trap.timer = randomFloat(0.4f, 1.8f);
				trap.facingRight = false;   // guards the approach from the left
			}
			data.hazards.push_back(trap);
		}

		// Keep the walkway dressing clear of the kill zones now that every trap is placed.
		data.props.erase(std::remove_if(data.props.begin(), data.props.end(), [&](const Prop& p)
		{
			for (const auto& h : data.hazards)
			{
				if (std::abs((h.bounds.position.x + h.bounds.size.x * 0.5f) - p.position.x) < 130.f) return true;
			}
			return false;
		}), data.props.end());

		// 6. Enemies (Ronin, Shuriken Acolytes, Shadow Brutes) + Bosses
		const float hpMult = (mode == GameMode::Nightmare) ? 2.8f : 1.f;
		const int minionCount = bossLevel ? 3 : std::min(7, 3 + clampedTier / 2);
		const float enemyStart = 560.f;
		const float enemyEnd = bossLevel ? 2020.f : (WorldWidth - 360.f);
		const float enemyStep = (enemyEnd - enemyStart) / static_cast<float>(std::max(1, minionCount));

		for (int i = 0; i < minionCount; ++i)
		{
			const float prefX = enemyStart + static_cast<float>(i) * enemyStep + randomFloat(-40.f, 40.f);
			const float x = safeGroundX(data.platforms, prefX);
			const auto [spanMin, spanMax] = groundSpanForX(data.platforms, x);

			EnemyType etype = EnemyType::Ronin;
			if (clampedTier >= 2 && i % 3 == 1) etype = EnemyType::ShurikenAcolyte;
			else if (clampedTier >= 3 && i % 4 == 2) etype = EnemyType::ShadowBrute;

			float baseHp = 2.5f + static_cast<float>(clampedTier) * 0.95f;
			float speed = 64.f + static_cast<float>(clampedTier) * 4.5f;
			float height = 54.f;
			if (etype == EnemyType::ShurikenAcolyte)
			{
				baseHp *= 0.85f;
				speed *= 0.9f;
			}
			else if (etype == EnemyType::ShadowBrute)
			{
				baseHp *= 1.65f;
				speed *= 0.72f;
				height = 64.f;
			}
			Enemy e;
			e.position = {x, GroundY - height};
			e.health = baseHp * hpMult;
			e.maxHealth = e.health;
			e.speed = speed;
			e.attackTimer = randomFloat(0.8f, 1.8f);
			e.patrolMinX = spanMin;
			e.patrolMaxX = spanMax;
			e.type = etype;
			e.boss = false;
			e.alive = true;
			data.enemies.push_back(e);
		}

		// Skeleton bats sweep in above the ground route (extra airborne enemies)
		const int batCount = (clampedTier >= 2) ? std::min(4, 1 + (clampedTier - 1) / 4) : 0;
		for (int i = 0; i < batCount; ++i)
		{
			const float span = enemyEnd - enemyStart;
			const float prefX = enemyStart + span * ((static_cast<float>(i) + 0.6f) / static_cast<float>(batCount)) + randomFloat(-50.f, 50.f);
			const float x = safeGroundX(data.platforms, prefX);
			const auto [spanMin, spanMax] = groundSpanForX(data.platforms, x);

			float baseHp = 2.5f + static_cast<float>(clampedTier) * 0.95f;
			Enemy bat;
			bat.position = {x, GroundY - randomFloat(160.f, 240.f)};
			bat.health = baseHp * 0.7f * hpMult;
			bat.maxHealth = bat.health;
			bat.speed = (64.f + static_cast<float>(clampedTier) * 4.5f) * 1.1f;
			bat.attackTimer = randomFloat(0.9f, 1.9f);
			bat.patrolMinX = spanMin;
			bat.patrolMaxX = spanMax;
			bat.type = EnemyType::SkeletonBat;
			bat.boss = false;
			bat.alive = true;
			data.enemies.push_back(bat);
		}

		if (bossLevel)
		{
			const float bossHp = (18.f + static_cast<float>(clampedTier) * 3.4f) * hpMult;
			const float atkInterval = std::max(1.25f, 2.8f - static_cast<float>(clampedTier) * 0.08f);
			const auto [arenaMin, arenaMax] = groundSpanForX(data.platforms, 2750.f);

			auto makeBoss = [&](float x, EnemyType bType, float speed, float timerOffset)
			{
				Enemy b;
				b.position = {safeGroundX(data.platforms, x), GroundY - 88.f};
				b.health = bossHp;
				b.maxHealth = bossHp;
				b.speed = speed;
				b.attackTimer = atkInterval * timerOffset;
				b.patrolMinX = arenaMin;
				b.patrolMaxX = arenaMax;
				b.type = bType;
				b.boss = true;
				b.alive = true;
				return b;
			};

			if (clampedTier == 5)
			{
				data.enemies.push_back(makeBoss(2780.f, EnemyType::BossOni, 78.f, 0.75f));
			}
			else if (clampedTier == 10)
			{
				data.enemies.push_back(makeBoss(2650.f, EnemyType::BossKunoichi, 108.f, 0.55f));
				data.enemies.push_back(makeBoss(2920.f, EnemyType::BossKunoichi, 118.f, 1.05f));
			}
			else
			{
				data.enemies.push_back(makeBoss(2820.f, EnemyType::BossShogun, 102.f, 0.65f));
			}
		}

		// 7. Ambient Weather Particles
		const int weatherCount = (theme.weather == WeatherType::Rain) ? 90 : 48;
		for (int i = 0; i < weatherCount; ++i)
		{
			WeatherParticle wp;
			wp.position = {randomFloat(0.f, static_cast<float>(ScreenWidth)), randomFloat(0.f, static_cast<float>(ScreenHeight))};
			wp.phase = randomFloat(0.f, Pi * 2.f);
			switch (theme.weather)
			{
			case WeatherType::Rain:
				wp.velocity = {-110.f, randomFloat(520.f, 700.f)};
				wp.size = randomFloat(10.f, 18.f);
				wp.alpha = randomFloat(75.f, 145.f);
				break;
			case WeatherType::Snow:
				wp.velocity = {randomFloat(-24.f, -8.f), randomFloat(45.f, 95.f)};
				wp.size = randomFloat(2.f, 4.2f);
				wp.alpha = randomFloat(110.f, 200.f);
				break;
			case WeatherType::Sakura:
			case WeatherType::AutumnLeaves:
				wp.velocity = {randomFloat(-55.f, -20.f), randomFloat(32.f, 65.f)};
				wp.size = randomFloat(4.f, 7.f);
				wp.alpha = randomFloat(140.f, 210.f);
				break;
			case WeatherType::Embers:
			case WeatherType::VoidSparks:
				wp.velocity = {randomFloat(-18.f, 18.f), randomFloat(-75.f, -32.f)};
				wp.size = randomFloat(2.f, 4.f);
				wp.alpha = randomFloat(130.f, 220.f);
				break;
			default: // Fireflies, Ash
				wp.velocity = {randomFloat(-16.f, 16.f), randomFloat(-18.f, 18.f)};
				wp.size = randomFloat(2.2f, 4.f);
				wp.alpha = randomFloat(120.f, 220.f);
				break;
			}
			data.weather.push_back(wp);
		}

		return data;
	}

	LevelData LevelBuilder::buildEndlessArena(std::mt19937& rng)
	{
		LevelData data;
		const DungeonTheme& theme = Themes[14]; // Shogun Citadel aesthetic for endless arena

		Platform ground;
		ground.bounds = makeRect(0.f, GroundY, EndlessWorldWidth, 160.f);
		ground.isGround = true;
		data.platforms.push_back(ground);

		const std::array<sf::FloatRect, 5> arenaPlats{{
			makeRect(210.f, 505.f, 185.f, 185.f * 1408.f / 9808.f),
			makeRect(1405.f, 505.f, 185.f, 185.f * 1408.f / 9808.f),
			makeRect(520.f, 430.f, 195.f, 195.f * 1408.f / 9808.f),
			makeRect(1085.f, 430.f, 195.f, 195.f * 1408.f / 9808.f),
			makeRect(785.f, 340.f, 230.f, 230.f * 1408.f / 9808.f)
		}};
		for (const auto& rect : arenaPlats)
		{
			Platform p;
			p.bounds = rect;
			p.origin = rect.position;
			p.oneWay = true;
			p.tint = {220, 155, 160};
			data.platforms.push_back(p);
		}

		// Central shrine checkpoint + side fire hazards
		data.checkpoints.push_back({{EndlessWorldWidth * 0.5f, GroundY}, true});
		data.hazards.push_back({makeRect(440.f, GroundY - 42.f, 46.f, 42.f), HazardType::Flame, 0.f});
		data.hazards.push_back({makeRect(1318.f, GroundY - 42.f, 46.f, 42.f), HazardType::Flame, 1.8f});

		// A single mace sweeping the eastern arena keeps endless waves honest.
		Hazard arenaMace;
		arenaMace.type = HazardType::SwingingMace;
		arenaMace.pivotX = EndlessWorldWidth * 0.5f + 320.f;
		arenaMace.pivotY = GroundY - 240.f;
		arenaMace.chainLength = 190.f;
		arenaMace.phase = 0.9f;
		arenaMace.bounds = makeRect(arenaMace.pivotX - 26.f, GroundY - 76.f, 52.f, 52.f);
		data.hazards.push_back(arenaMace);

		data.props.push_back({{150.f, GroundY + 2.f}, PropType::LanternTower});
		data.props.push_back({{EndlessWorldWidth - 150.f, GroundY + 2.f}, PropType::StoneLantern});
		data.props.push_back({{EndlessWorldWidth * 0.5f - 300.f, GroundY + 2.f}, PropType::CrateBanner});

		// Embers weather
		auto randomFloat = [&rng](float minVal, float maxVal)
		{
			return std::uniform_real_distribution<float>(minVal, maxVal)(rng);
		};
		for (int i = 0; i < 55; ++i)
		{
			WeatherParticle wp;
			wp.position = {randomFloat(0.f, static_cast<float>(ScreenWidth)), randomFloat(0.f, static_cast<float>(ScreenHeight))};
			wp.phase = randomFloat(0.f, Pi * 2.f);
			wp.velocity = {randomFloat(-22.f, 22.f), randomFloat(-80.f, -35.f)};
			wp.size = randomFloat(2.f, 4.2f);
			wp.alpha = randomFloat(140.f, 225.f);
			data.weather.push_back(wp);
		}
		(void)theme;
		return data;
	}

	std::vector<Enemy> LevelBuilder::spawnEndlessWave(int wave, std::mt19937& rng)
	{
		std::vector<Enemy> result;
		const int w = std::max(1, wave);
		auto randomFloat = [&rng](float minVal, float maxVal)
		{
			return std::uniform_real_distribution<float>(minVal, maxVal)(rng);
		};

		const int minionCount = std::min(16, 2 + w + w / 2);
		const float hpScale = 1.f + static_cast<float>(w - 1) * 0.22f;
		const float speedScale = 1.f + std::min(0.95f, static_cast<float>(w - 1) * 0.055f);

		for (int i = 0; i < minionCount; ++i)
		{
			const bool spawnLeft = (i % 2 == 0);
			const float spawnX = spawnLeft ? randomFloat(65.f, 260.f) : randomFloat(EndlessWorldWidth - 280.f, EndlessWorldWidth - 90.f);

			EnemyType etype = EnemyType::Ronin;
			if (w >= 2 && i % 3 == 1) etype = EnemyType::ShurikenAcolyte;
			else if (w >= 3 && i % 4 == 2) etype = EnemyType::ShadowBrute;
			else if (w >= 2 && i % 4 == 3) etype = EnemyType::SkeletonBat;

			float baseHp = 2.6f * hpScale;
			float baseSpeed = 72.f * speedScale;
			float height = 54.f;
			if (etype == EnemyType::ShurikenAcolyte)
			{
				baseHp *= 0.85f;
				baseSpeed *= 0.92f;
			}
			else if (etype == EnemyType::ShadowBrute)
			{
				baseHp *= 1.75f;
				baseSpeed *= 0.78f;
				height = 64.f;
			}
			else if (etype == EnemyType::SkeletonBat)
			{
				baseHp *= 0.75f;
				baseSpeed *= 1.05f;
				height = 40.f;
			}

			Enemy e;
			e.position = {spawnX, GroundY - height};
			if (etype == EnemyType::SkeletonBat) e.position.y = GroundY - randomFloat(170.f, 250.f);
			e.health = baseHp;
			e.maxHealth = baseHp;
			e.speed = baseSpeed;
			e.attackTimer = randomFloat(0.6f, 1.5f);
			e.patrolMinX = 28.f;
			e.patrolMaxX = EndlessWorldWidth - 78.f;
			e.type = etype;
			e.boss = false;
			e.alive = true;
			result.push_back(e);
		}

		if (w % 5 == 0)
		{
			const int bossCycle = (w / 5 - 1) % 3;
			const EnemyType bType = (bossCycle == 0) ? EnemyType::BossOni
				: (bossCycle == 1 ? EnemyType::BossKunoichi : EnemyType::BossShogun);
			const float bossHp = (18.f + static_cast<float>(w) * 2.6f);

			auto makeWaveBoss = [&](float x, EnemyType type, float spd)
			{
				Enemy b;
				b.position = {x, GroundY - 88.f};
				b.health = bossHp;
				b.maxHealth = bossHp;
				b.speed = spd * speedScale;
				b.attackTimer = 1.1f;
				b.patrolMinX = 36.f;
				b.patrolMaxX = EndlessWorldWidth - 104.f;
				b.type = type;
				b.boss = true;
				b.alive = true;
				return b;
			};

			result.push_back(makeWaveBoss(EndlessWorldWidth - 180.f, bType, 86.f));
			if (w >= 10 && bType == EnemyType::BossKunoichi)
			{
				result.push_back(makeWaveBoss(140.f, EnemyType::BossKunoichi, 94.f));
			}
		}

		return result;
	}
}
