#include "Game.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>

namespace ninja_lirux
{
	Game::Game(sf::RenderWindow& renderWindow, const sf::Font& gameFont)
		: window(renderWindow), font(gameFont)
	{
		assets.beginLoading();
		loadProgress();
		if (fullscreen) applyDisplayMode();

		// Petals and embers for the loading screen backdrop.
		std::uniform_real_distribution<float> screenX(0.f, static_cast<float>(ScreenWidth));
		std::uniform_real_distribution<float> screenY(0.f, static_cast<float>(ScreenHeight));
		std::uniform_real_distribution<float> fallSpeed(14.f, 46.f);
		std::uniform_real_distribution<float> petalSize(2.4f, 5.6f);
		std::uniform_real_distribution<float> spinSpeed(-48.f, 48.f);
		loadingPetals.reserve(54);
		for (int i = 0; i < 54; ++i)
		{
			const bool ember = (i % 5 == 0);
			loadingPetals.push_back({
				{screenX(rng), screenY(rng)},
				{ember ? 6.f : 14.f + fallSpeed(rng) * 0.45f, ember ? -26.f : fallSpeed(rng)},
				petalSize(rng) * (ember ? 0.55f : 1.f),
				screenX(rng) * 0.7f,
				spinSpeed(rng),
				screenX(rng) * 0.05f,
				ember ? sf::Color(206, 150, 255, 150) : sf::Color(214, 176, 255, 108)
			});
		}
	}

	Game::~Game()
	{
		saveProgress();
	}

	void Game::run()
	{
		while (window.isOpen())
		{
			const float dt = std::min(clock.restart().asSeconds(), 0.033f);
			pollEvents();
			update(dt);
			render();
		}
	}

	void Game::pollEvents()
	{
		while (const std::optional event = window.pollEvent())
		{
			if (event->is<sf::Event::Closed>())
			{
				window.close();
			}
			if (event->is<sf::Event::KeyPressed>() &&
				event->getIf<sf::Event::KeyPressed>()->code == sf::Keyboard::Key::Escape)
			{
				if (screen == Screen::Playing)
				{
					settingsReturn = Screen::Playing;
					settingsChoice = 0;
					screen = Screen::Settings;
				}
				else if (screen == Screen::Settings)
				{
					screen = (settingsReturn == Screen::Playing) ? Screen::Playing : Screen::Lobby;
				}
				else if (screen == Screen::ModeSelect)
				{
					screen = Screen::StorySelect;
				}
				else if (screen != Screen::Title && screen != Screen::Loading && screen != Screen::Ending)
				{
					returnToLobby();
				}
			}
		}
	}

	void Game::updateInputSnapshot()
	{
		prevKeys = currKeys;
		const bool focused = window.hasFocus();
		for (std::size_t i = 0; i < currKeys.size(); ++i)
		{
			currKeys[i] = focused && sf::Keyboard::isKeyPressed(static_cast<sf::Keyboard::Key>(i));
		}

		const bool ml = focused && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
		const bool mr = focused && sf::Mouse::isButtonPressed(sf::Mouse::Button::Right);
		mouseLeftClicked = ml && !prevMouseLeft;
		mouseRightClicked = mr && !prevMouseRight;
		prevMouseLeft = ml;
		prevMouseRight = mr;

		mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window), uiView);
	}

	bool Game::keyDown(sf::Keyboard::Key key) const
	{
		const auto idx = static_cast<std::size_t>(key);
		return idx < currKeys.size() && currKeys[idx];
	}

	bool Game::keyJustPressed(sf::Keyboard::Key key) const
	{
		const auto idx = static_cast<std::size_t>(key);
		return idx < currKeys.size() && currKeys[idx] && !prevKeys[idx];
	}

	bool Game::isHovering(sf::FloatRect rect) const
	{
		return rect.contains(mousePos);
	}

	float Game::activeWorldWidth() const
	{
		return (gameMode == GameMode::Endless) ? EndlessWorldWidth : WorldWidth;
	}

	sf::FloatRect Game::playerHitbox() const
	{
		const float bodyBottom = playerPosition.y + 58.f;
		const float bodyHeight = crouching ? 30.f : 54.f;
		return makeRect(playerPosition.x + 8.f, bodyBottom - bodyHeight, 32.f, bodyHeight);
	}

	int Game::healthCapacity() const
	{
		if (gameMode == GameMode::Nightmare) return 1;
		return (avatarClass == AvatarClass::Marksman) ? 4 : 5;
	}

	void Game::saveProgress()
	{
		std::ofstream save("NinjaLirux.save", std::ios::trunc);
		if (!save)
		{
			saveWarning = true;
			return;
		}
		save << coins << ' ' << unlockedTier << ' ' << skinIndex << ' ' << swordLevel << ' ' << shurikenLevel;
		for (bool owned : ownedSkins) save << ' ' << owned;
		save << ' ' << (audio.isSfxEnabled() ? 1 : 0) << ' ' << (audio.isMusicEnabled() ? 1 : 0);
		save << ' ' << static_cast<int>(avatarClass) << ' ' << equippedKatana << ' ' << equippedBow
			<< ' ' << highestWave << ' ' << totalKills;
		for (bool owned : ownedKatanas) save << ' ' << owned;
		for (bool owned : ownedBows) save << ' ' << owned;
		save << ' ' << (princessUnlocked ? 1 : 0);
		save << ' ' << royalFocusLevel << ' ' << moonBloomLevel << ' ' << (fullscreen ? 1 : 0);
		save << '\n';
		saveWarning = !save.good();
	}

	void Game::loadProgress()
	{
		std::ifstream save("NinjaLirux.save");
		if (!save) return;
		int savedCoins = 0, savedTier = 1, savedSkin = 0, savedSword = 0, savedShuriken = 0;
		std::array<bool, 5> savedOwned{{true, false, false, false, false}};
		if (!(save >> savedCoins >> savedTier >> savedSkin >> savedSword >> savedShuriken)) return;
		for (auto& owned : savedOwned)
		{
			int val = 0;
			if (!(save >> val)) return;
			owned = (val != 0);
		}
		coins = std::max(0, savedCoins);
		unlockedTier = std::clamp(savedTier, 1, 15);
		swordLevel = std::clamp(savedSword, 0, MaxUpgradeLevel);
		shurikenLevel = std::clamp(savedShuriken, 0, MaxUpgradeLevel);
		ownedSkins = savedOwned;
		ownedSkins[0] = true;
		skinIndex = std::clamp(savedSkin, 0, 4);
		if (!ownedSkins[static_cast<std::size_t>(skinIndex)]) skinIndex = 0;

		int savedSfx = 1, savedMusic = 1;
		if (save >> savedSfx >> savedMusic)
		{
			audio.setSfxEnabled(savedSfx != 0);
			audio.setMusicEnabled(savedMusic != 0);
		}
		int savedAvatar = 0, savedKatana = 0, savedBow = 0, savedBestWave = 0, savedTotalKills = 0;
		if (save >> savedAvatar >> savedKatana >> savedBow >> savedBestWave >> savedTotalKills)
		{
			avatarClass = (savedAvatar == 1) ? AvatarClass::Marksman
				: (savedAvatar == 2 ? AvatarClass::Princess : AvatarClass::Shinobi);
			highestWave = std::max(0, savedBestWave);
			totalKills = std::max(0, savedTotalKills);
			for (auto& ok : ownedKatanas)
			{
				int v = 0;
				if (save >> v) ok = (v != 0);
			}
			for (auto& ob : ownedBows)
			{
				int v = 0;
				if (save >> v) ob = (v != 0);
			}
			int savedPrincessUnlock = 0;
			if (save >> savedPrincessUnlock) princessUnlocked = (savedPrincessUnlock != 0);
			int savedFocus = 0, savedBloom = 0;
			if (save >> savedFocus >> savedBloom)
			{
				royalFocusLevel = std::clamp(savedFocus, 0, MaxUpgradeLevel);
				moonBloomLevel = std::clamp(savedBloom, 0, MaxUpgradeLevel);
			}
			int savedFullscreen = 0;
			if (save >> savedFullscreen) fullscreen = (savedFullscreen != 0);
			if (avatarClass == AvatarClass::Princess && !princessUnlocked) avatarClass = AvatarClass::Shinobi;
			ownedKatanas[0] = true;
			ownedBows[0] = true;
			equippedKatana = std::clamp(savedKatana, 0, 4);
			if (!ownedKatanas[static_cast<std::size_t>(equippedKatana)]) equippedKatana = 0;
			equippedBow = std::clamp(savedBow, 0, 4);
			if (!ownedBows[static_cast<std::size_t>(equippedBow)]) equippedBow = 0;
		}
	}

	void Game::refreshUiView()
	{
		const sf::Vector2u size = window.getSize();
		uiView = sf::View(sf::FloatRect({0.f, 0.f},
			{static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}));
		if (size.x == 0 || size.y == 0) return;

		// Letterbox the fixed play area into the real screen so nothing stretches.
		const float fit = std::min(static_cast<float>(size.x) / static_cast<float>(ScreenWidth),
			static_cast<float>(size.y) / static_cast<float>(ScreenHeight));
		const float viewW = static_cast<float>(ScreenWidth) * fit / static_cast<float>(size.x);
		const float viewH = static_cast<float>(ScreenHeight) * fit / static_cast<float>(size.y);
		uiView.setViewport(sf::FloatRect({(1.f - viewW) * 0.5f, (1.f - viewH) * 0.5f}, {viewW, viewH}));
	}

	void Game::applyDisplayMode()
	{
		if (fullscreen)
		{
			window.create(sf::VideoMode::getDesktopMode(), "Ninja Lirux 2.0",
				sf::Style::Titlebar | sf::Style::Close, sf::State::Fullscreen);
		}
		else
		{
			window.create(sf::VideoMode({ScreenWidth, ScreenHeight}), "Ninja Lirux 2.0",
				sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed);
		}
		window.setFramerateLimit(60);
		window.setKeyRepeatEnabled(false);
		refreshUiView();
	}

	void Game::returnToLobby()
	{
		enemies.clear();
		projectiles.clear();
		particles.clear();
		afterimages.clear();
		floatingTexts.clear();
		levelCoins.clear();
		pickups.clear();
		checkpoints.clear();
		hazards.clear();
		platforms.clear();
		props.clear();
		crouching = false;
		playerMoving = false;
		audio.stopEndingSong();
		audio.setBossIntensity(false);
		playerPosition = {90.f, GroundY - 62.f};
		playerVelocity = {0.f, 0.f};
		cameraX = 0.f;
		screen = Screen::Lobby;
		saveProgress();
	}

	void Game::startLevel(int level)
	{
		if (gameMode == GameMode::Endless)
		{
			startEndlessMode();
			return;
		}

		tier = std::clamp(level, 1, 15);
		screen = Screen::Playing;
		audio.stopEndingSong();
		checkpointX = 90.f;
		playerPosition = {90.f, GroundY - 62.f};
		playerVelocity = {0.f, 0.f};
		crouching = false;
		playerMoving = false;
		grounded = true;
		facingRight = true;
		doubleJumpAvailable = true;
		airDashAvailable = true;
		bossIntroPlayed = false;

		hp = healthCapacity();
		ammo = 5;
		ammoRegenTimer = 0.f;
		ultimate = 0.f;
		bloomBuffTimer = bloomAnimTimer = 0.f;
		comboStep = 0;
		styleCombo = 0;
		runKills = 0;
		marksmanShotCount = 0;
		styleComboTimer = 0.f;
		shieldCooldown = shieldTime = parryWindowTimer = 0.f;
		attackTime = throwTime = dashTime = dashCooldown = dashAfterimageTimer = 0.f;
		hurtTime = comboResetTime = invulnerableTime = ultimateFlash = 0.f;
		hitstopTimer = shakeTrauma = 0.f;
		coyoteTimer = jumpBufferTimer = dropThroughTimer = 0.f;
		levelTime = 0.f;
		deathAnimTimer = 0.f;
		cameraX = 0.f;
		rescuePhase = 0;
		rescueTimer = 0.f;
		endingTimer = 0.f;

		LevelData data = LevelBuilder::build(tier, gameMode, rng);
		platforms = std::move(data.platforms);
		groundGaps = std::move(data.groundGaps);
		levelCoins = std::move(data.coins);
		pickups = std::move(data.pickups);
		checkpoints = std::move(data.checkpoints);
		hazards = std::move(data.hazards);
		props = std::move(data.props);
		enemies = std::move(data.enemies);

		// Keep the Shogun's cage lit and uncluttered on the final tier.
		if (tier == 15)
		{
			std::erase_if(props, [](const Prop& prop)
			{
				return std::abs(prop.position.x - PrincessCageX) < 200.f;
			});
			std::erase_if(levelCoins, [](const CollectibleCoin& coin)
			{
				return std::abs(coin.position.x - PrincessCageX) < 130.f;
			});
			std::erase_if(platforms, [](const Platform& plat)
			{
				if (plat.isGround || plat.moving) return false;
				const float centreX = plat.bounds.position.x + plat.bounds.size.x * 0.5f;
				return std::abs(centreX - PrincessCageX) < 190.f;
			});
		}
		weatherParticles = std::move(data.weather);
		projectiles.clear();
		particles.clear();
		afterimages.clear();
		floatingTexts.clear();

		audio.setBossIntensity(false);
	}

	void Game::startEndlessMode()
	{
		gameMode = GameMode::Endless;
		tier = 15; // Citadel night aesthetic
		screen = Screen::Playing;
		checkpointX = EndlessWorldWidth * 0.5f;
		playerPosition = {EndlessWorldWidth * 0.5f - 24.f, GroundY - 62.f};
		playerVelocity = {0.f, 0.f};
		crouching = false;
		playerMoving = false;
		grounded = true;
		facingRight = true;
		doubleJumpAvailable = true;
		airDashAvailable = true;
		bossIntroPlayed = false;

		hp = healthCapacity();
		ammo = 5;
		ammoRegenTimer = 0.f;
		ultimate = 25.f;
		bloomBuffTimer = bloomAnimTimer = 0.f;
		comboStep = 0;
		styleCombo = 0;
		runKills = 0;
		marksmanShotCount = 0;
		currentWave = 1;
		newWaveRecord = false;
		waveCooldownTimer = 0.f;
		styleComboTimer = 0.f;
		shieldCooldown = shieldTime = parryWindowTimer = 0.f;
		attackTime = throwTime = dashTime = dashCooldown = dashAfterimageTimer = 0.f;
		hurtTime = comboResetTime = invulnerableTime = ultimateFlash = 0.f;
		hitstopTimer = shakeTrauma = 0.f;
		coyoteTimer = jumpBufferTimer = dropThroughTimer = 0.f;
		levelTime = 0.f;
		deathAnimTimer = 0.f;
		cameraX = std::clamp(playerPosition.x - 640.f, 0.f, EndlessWorldWidth - static_cast<float>(ScreenWidth));

		LevelData data = LevelBuilder::buildEndlessArena(rng);
		platforms = std::move(data.platforms);
		groundGaps.clear();
		props.clear();
		levelCoins.clear();
		pickups.clear();
		checkpoints = std::move(data.checkpoints);
		hazards = std::move(data.hazards);
		weatherParticles = std::move(data.weather);
		enemies = LevelBuilder::spawnEndlessWave(currentWave, rng);
		projectiles.clear();
		particles.clear();
		afterimages.clear();
		floatingTexts.clear();

		if (currentWave > highestWave)
		{
			highestWave = currentWave;
			newWaveRecord = true;
			saveProgress();
		}
		spawnFloatingText({playerPosition.x + 24.f, 250.f}, "WAVE 1 - FIGHT!", {255, 220, 120}, 24);
		audio.setBossIntensity(false);
	}

	void Game::handleDeath()
	{
		if (screen != Screen::Playing) return;
		audio.setBossIntensity(false);
		if (gameMode == GameMode::Nightmare)
		{
			tier = 1;
			unlockedTier = 1;
		}
		if (gameMode == GameMode::Endless && currentWave > highestWave)
		{
			highestWave = currentWave;
			newWaveRecord = true;
		}
		saveProgress();
		deathAnimTimer = 0.85f;
		screen = Screen::GameOver;
	}

	void Game::applyDamage(int amount, float knockbackDir)
	{
		if (screen != Screen::Playing || invulnerableTime > 0.f) return;
		hp = std::max(0, hp - amount);
		styleCombo = 0;
		styleComboTimer = 0.f;
		addShake(0.65f);
		hitstopTimer = 0.045f;
		spawnBurst(playerPosition + sf::Vector2f(24.f, 28.f), {255, 85, 95}, 12, 1.2f, true);
		spawnFloatingText(playerPosition + sf::Vector2f(24.f, -8.f), "-" + std::to_string(amount) + " HP", {255, 105, 110}, 16);
		if (knockbackDir != 0.f)
		{
			playerVelocity.x = knockbackDir * 240.f;
			playerVelocity.y = -260.f;
			grounded = false;
		}
		if (hp == 0)
		{
			handleDeath();
		}
		else
		{
			hurtTime = 0.9f;
			invulnerableTime = 1.05f;
		}
	}

	void Game::triggerParry(sf::Vector2f location, Enemy* attacker)
	{
		audio.play(SoundEffect::Parry, 1.05f, 1.15f);
		hitstopTimer = 0.07f;
		addShake(0.45f);
		invulnerableTime = std::max(invulnerableTime, 0.35f);
		shieldCooldown = std::min(shieldCooldown, 0.85f);
		ammo = std::min(5, ammo + 1);
		ultimate = std::min(100.f, ultimate + 18.f);
		++styleCombo;
		styleComboTimer = 3.2f;

		spawnBurst(location, {255, 226, 118}, 16, 1.4f, true);
		spawnFloatingText(location + sf::Vector2f(0.f, -24.f), "PARRY!", {255, 224, 110}, 18);

		if (attacker != nullptr)
		{
			attacker->stunTimer = attacker->boss ? 1.05f : 1.45f;
			attacker->meleeWinding = false;
			if (attacker->boss) attacker->bossAction = BossAction::Chase;
			attacker->hitFlash = 0.25f;
			attacker->velocity.x = (attacker->position.x >= playerPosition.x ? 1.f : -1.f) * (attacker->boss ? 120.f : 220.f);
		}
	}

	void Game::addShake(float amount)
	{
		shakeTrauma = std::min(1.f, shakeTrauma + amount);
	}

	void Game::spawnBurst(sf::Vector2f origin, sf::Color color, int amount, float speedScale, bool additive)
	{
		for (int i = 0; i < amount; ++i)
		{
			const float angle = std::uniform_real_distribution<float>(0.f, Pi * 2.f)(rng);
			const float speed = std::uniform_real_distribution<float>(55.f, 220.f)(rng) * speedScale;
			const float life = std::uniform_real_distribution<float>(0.22f, 0.52f)(rng);
			const float size = std::uniform_real_distribution<float>(2.f, 4.5f)(rng);
			particles.push_back({
				origin,
				{std::cos(angle) * speed, std::sin(angle) * speed},
				color,
				size,
				life,
				life,
				additive ? 120.f : 310.f,
				additive
			});
		}
	}

	void Game::spawnFloatingText(sf::Vector2f pos, const std::string& label, sf::Color color, unsigned size)
	{
		floatingTexts.push_back({pos, {0.f, -58.f}, label, color, size, 0.85f, 0.85f});
	}

	float Game::playerDamageMult() const
	{
		// Moon Bloom doubles every hit the princess lands while the petal aura holds.
		return (avatarClass == AvatarClass::Princess && bloomBuffTimer > 0.f) ? 2.f : 1.f;
	}

	void Game::hitEnemiesInArc(float range, float damage, bool finisher, float chillDur, bool shockwave)
	{
		int hitCount = 0;
		const WeaponDef& katana = Katanas[static_cast<std::size_t>(equippedKatana)];
		const sf::Color sparkColor = (avatarClass == AvatarClass::Shinobi) ? katana.glowColor : Skins[static_cast<std::size_t>(skinIndex)].trail;

		for (auto& enemy : enemies)
		{
			if (!enemy.alive) continue;
			const float enemyCenter = enemy.position.x + (enemy.boss ? 34.f : 21.f);
			const float playerCenter = playerPosition.x + 24.f;
			const float dx = enemyCenter - playerCenter;
			const bool inFront = (facingRight && dx >= -22.f && dx <= range) ||
				(!facingRight && dx <= 22.f && dx >= -range);
			if (!inFront) continue;
			if (std::abs((enemy.position.y + (enemy.boss ? 44.f : 27.f)) - (playerPosition.y + 30.f)) > 98.f) continue;

			const float finalDamage = damage * playerDamageMult() * (enemy.stunTimer > 0.f ? 1.5f : 1.f);
			enemy.health -= finalDamage;
			enemy.hitFlash = 0.22f;
			if (chillDur > 0.f) enemy.chillTimer = std::max(enemy.chillTimer, chillDur);
			if (shockwave && finisher) enemy.stunTimer = std::max(enemy.stunTimer, enemy.boss ? 0.35f : 0.7f);
			ultimate = std::min(100.f, ultimate + (enemy.boss ? 11.f : 18.f));

			const float kbDir = facingRight ? 1.f : -1.f;
			float kbForce = finisher ? 250.f : 135.f;
			if (enemy.type == EnemyType::ShadowBrute) kbForce *= 0.45f;
			if (enemy.boss) kbForce *= 0.25f;
			enemy.velocity.x = kbDir * kbForce;

			++hitCount;
			++styleCombo;
			styleComboTimer = 3.0f;

			const int displayDmg = std::max(1, static_cast<int>(std::round(finalDamage * 10.f)));
			const sf::Color dmgColor = enemy.stunTimer > 0.f ? sf::Color(255, 224, 110)
				: (finisher ? sparkColor : sf::Color(246, 248, 245));
			spawnFloatingText({enemyCenter, enemy.position.y - 6.f},
				(enemy.stunTimer > 0.f ? "CRIT " : "") + std::to_string(displayDmg), dmgColor, finisher ? 17 : 14);
			spawnBurst({enemyCenter, enemy.position.y + 26.f}, sparkColor, finisher ? 12 : 6, finisher ? 1.25f : 0.9f, true);
		}

		if (hitCount > 0)
		{
			audio.play(SoundEffect::EnemyHit, finisher ? 0.92f : 1.05f, 1.f);
			hitstopTimer = finisher ? 0.055f : 0.028f;
			addShake(finisher ? 0.36f : 0.16f);
			if (finisher) ammo = std::min(5, ammo + 1);
		}
	}

	void Game::firePlayerArrow(const WeaponDef& bow, float angleOffsetDeg, float damageScale, bool isCrit)
	{
		const float dir = facingRight ? 1.f : -1.f;
		const float rad = angleOffsetDeg * (Pi / 180.f);
		const float speed = bow.reachOrSpeed;
		const sf::Vector2f vel{
			dir * std::cos(rad) * speed,
			std::sin(rad) * speed
		};
		const float baseDmg = (1.15f + static_cast<float>(shurikenLevel) * 0.26f) * bow.damageMult * damageScale * (isCrit ? 1.55f : 1.f);
		projectiles.push_back({
			playerPosition + sf::Vector2f(facingRight ? 46.f : 2.f, 26.f),
			vel,
			0.f,
			baseDmg,
			6.f,
			bow.pierceCount,
			bow.chillDuration,
			isCrit ? sf::Color(255, 224, 112) : bow.glowColor,
			true,
			false,
			false,
			true,
			isCrit,
			true
		});
	}

	void Game::update(float dt)
	{
		updateInputSnapshot();

		// F11 flips windowed / fullscreen from any screen, and remembers it.
		if (keyJustPressed(sf::Keyboard::Key::F11))
		{
			fullscreen = !fullscreen;
			applyDisplayMode();
			saveProgress();
		}

		updateWeather(dt);

		if (screen == Screen::Loading)
		{
			updateLoading(dt);
			return;
		}

		if (screen == Screen::GameOver)
		{
			deathAnimTimer = std::max(0.f, deathAnimTimer - dt);
		}

		if ((screen == Screen::Playing || screen == Screen::Lobby) && mouseLeftClicked)
		{
			if (mousePos.x >= 1098.f && mousePos.x <= 1265.f && mousePos.y >= 42.f && mousePos.y <= 74.f)
			{
				settingsReturn = screen;
				settingsChoice = 0;
				screen = Screen::Settings;
				return;
			}
		}
		if (keyJustPressed(sf::Keyboard::Key::P) && (screen == Screen::Playing || screen == Screen::Lobby))
		{
			settingsReturn = screen;
			settingsChoice = 0;
			screen = Screen::Settings;
			return;
		}

		if (screen != Screen::Playing)
		{
			updateMenuScreens(dt);
			return;
		}

		updateGameplay(dt);
	}

	void Game::updateLoading(float dt)
	{
		loadingElapsed += dt;
		loadingTipTimer += dt;
		if (loadingTipTimer >= 2.6f)
		{
			loadingTipTimer = 0.f;
			loadingTipIndex = (loadingTipIndex + 1) % static_cast<int>(loading::Tips.size());
		}

		const float w = static_cast<float>(ScreenWidth);
		const float h = static_cast<float>(ScreenHeight);
		for (auto& petal : loadingPetals)
		{
			petal.phase += dt;
			petal.position.x += (petal.velocity.x + std::sin(petal.phase * 1.35f + petal.size) * 17.f) * dt;
			petal.position.y += petal.velocity.y * dt;
			petal.rotation += petal.spin * dt;
			if (petal.position.y > h + 26.f) petal.position.y = -22.f;
			if (petal.position.y < -30.f) petal.position.y = h + 20.f;
			if (petal.position.x > w + 30.f) petal.position.x = -24.f;
			if (petal.position.x < -30.f) petal.position.x = w + 24.f;
		}

		if (assets.loadingProgress() < 1.f)
		{
			assets.loadNextStage();
		}
		else if (!audioReady)
		{
			audio.initialize();
			audioReady = true;
		}

		const float target = assets.loadingProgress() * 0.93f + (audioReady ? 0.07f : 0.f);
		loadingShown = lerp(loadingShown, target, std::min(1.f, dt * 4.2f));
		if (loadingShown > 0.999f) loadingShown = 1.f;

		if (!loadingReady && assets.loadingProgress() >= 1.f && audioReady && loadingElapsed > 1.4f)
		{
			loadingReady = true;
			loadingFinishTimer = 0.f;
		}

		if (loadingReady)
		{
			loadingFinishTimer += dt;
			loadingShown = std::min(1.f, loadingShown + dt * 0.6f);
			const bool confirm = keyJustPressed(sf::Keyboard::Key::Enter) ||
				keyJustPressed(sf::Keyboard::Key::Space) ||
				mouseLeftClicked;
			if (loadingFinishTimer > 2.8f || (confirm && loadingFinishTimer > 0.5f))
			{
				beginTitle();
			}
		}
	}

	void Game::beginTitle()
	{
		auto titleData = LevelBuilder::build(1, GameMode::Normal, rng);
		weatherParticles = std::move(titleData.weather);
		loadingReady = false;
		screen = Screen::Title;
		audio.play(SoundEffect::Coin, 0.9f, 0.75f);
	}

	void Game::updateMenuScreens(float dt)
	{
		if (screen == Screen::Ending)
		{
			endingTimer += dt;
			audio.updateEndingSong(dt);
			bool anyPressed = false;
			for (std::size_t i = 0; i < currKeys.size(); ++i)
			{
				if (currKeys[i] && !prevKeys[i]) { anyPressed = true; break; }
			}
			if (endingTimer > 1.2f && (anyPressed || mouseLeftClicked))
			{
				audio.play(SoundEffect::Coin, 0.9f, 0.7f);
				endingTimer = 0.f;
				returnToLobby();
			}
			return;
		}

		const bool enter = keyJustPressed(sf::Keyboard::Key::Enter);
		const bool left = keyJustPressed(sf::Keyboard::Key::A) || keyJustPressed(sf::Keyboard::Key::Left);
		const bool right = keyJustPressed(sf::Keyboard::Key::D) || keyJustPressed(sf::Keyboard::Key::Right);
		const bool up = keyJustPressed(sf::Keyboard::Key::W) || keyJustPressed(sf::Keyboard::Key::Up);
		const bool down = keyJustPressed(sf::Keyboard::Key::S) || keyJustPressed(sf::Keyboard::Key::Down);

		if (screen == Screen::Title)
		{
			if (enter || mouseLeftClicked)
			{
				audio.play(SoundEffect::Coin, 0.85f, 0.7f);
				screen = Screen::StorySelect;
			}
			return;
		}

		if (screen == Screen::StorySelect)
		{
			if (left || up) storyIndex = (storyIndex + 2) % 3;
			if (right || down) storyIndex = (storyIndex + 1) % 3;
			if (keyJustPressed(sf::Keyboard::Key::Tab))
			{
				avatarClass = (avatarClass == AvatarClass::Shinobi) ? AvatarClass::Marksman : AvatarClass::Shinobi;
				audio.play(SoundEffect::Pickup, 1.1f, 0.7f);
				saveProgress();
			}
			if (mouseLeftClicked)
			{
				if (isHovering(makeRect(74.f, 540.f, 540.f, 52.f)))
				{
					avatarClass = AvatarClass::Shinobi;
					audio.play(SoundEffect::Pickup, 1.0f, 0.7f);
					saveProgress();
					return;
				}
				if (isHovering(makeRect(666.f, 540.f, 540.f, 52.f)))
				{
					avatarClass = AvatarClass::Marksman;
					audio.play(SoundEffect::Pickup, 1.15f, 0.7f);
					saveProgress();
					return;
				}
				for (int i = 0; i < 3; ++i)
				{
					const float y = 175.f + static_cast<float>(i) * 108.f;
					if (isHovering(makeRect(160.f, y, 960.f, 82.f)))
					{
						storyIndex = i;
						return;
					}
				}
				if (isHovering(makeRect(450.f, 616.f, 380.f, 48.f)))
				{
					screen = Screen::StoryIntro;
				}
				return;
			}
			if (enter) screen = Screen::StoryIntro;
			return;
		}

		if (screen == Screen::StoryIntro)
		{
			if (enter || mouseLeftClicked) screen = Screen::ModeSelect;
			return;
		}

		if (screen == Screen::ModeSelect)
		{
			if (left || up) modeChoice = (modeChoice + 2) % 3;
			if (right || down) modeChoice = (modeChoice + 1) % 3;
			if (mouseLeftClicked)
			{
				if (isHovering(makeRect(90.f, 240.f, 340.f, 240.f))) modeChoice = 0;
				else if (isHovering(makeRect(470.f, 240.f, 340.f, 240.f))) modeChoice = 1;
				else if (isHovering(makeRect(850.f, 240.f, 340.f, 240.f))) modeChoice = 2;
				else return;
			}
			if (enter || mouseLeftClicked)
			{
				gameMode = (modeChoice == 0) ? GameMode::Normal : (modeChoice == 1 ? GameMode::Nightmare : GameMode::Endless);
				hp = healthCapacity();
				tier = 1;
				if (gameMode == GameMode::Endless) startEndlessMode();
				else screen = Screen::Lobby;
			}
			return;
		}

		if (screen == Screen::CharacterSelect)
		{
			if (left) charChoice = (charChoice + 2) % 3;
			if (right) charChoice = (charChoice + 1) % 3;
			if (mouseLeftClicked)
			{
				for (int i = 0; i < 3; ++i)
				{
					const float x = 110.f + static_cast<float>(i) * 360.f;
					if (isHovering(makeRect(x, 214.f, 340.f, 382.f))) charChoice = i;
				}
			}
			if (enter || mouseLeftClicked)
			{
				if (mouseLeftClicked && isHovering(makeRect(78.f, 630.f, 240.f, 42.f)))
				{
					screen = Screen::Lobby;
					return;
				}
				const AvatarClass picked = (charChoice == 0) ? AvatarClass::Shinobi
					: (charChoice == 1 ? AvatarClass::Marksman : AvatarClass::Princess);
				if (picked == AvatarClass::Princess && !princessUnlocked)
				{
					audio.play(SoundEffect::Shield, 0.8f, 0.6f);
					return;
				}
				avatarClass = picked;
				audio.play(SoundEffect::Pickup, 1.1f, 0.8f);
				saveProgress();
				screen = Screen::Lobby;
			}
			return;
		}

		if (screen == Screen::Lobby)
		{
			if (left) lobbyChoice = (lobbyChoice + 5) % 6;
			if (right) lobbyChoice = (lobbyChoice + 1) % 6;
			if (up || down) lobbyChoice = (lobbyChoice + 3) % 6;
			// The armory has nothing for a magic user, so skip that card.
			if (avatarClass == AvatarClass::Princess && lobbyChoice == 2) lobbyChoice = 3;

			if (keyJustPressed(sf::Keyboard::Key::Tab))
			{
				charChoice = static_cast<int>(avatarClass);
				screen = Screen::CharacterSelect;
				return;
			}

			if (mouseLeftClicked)
			{
				// Avatar switcher pill at top-right/center
				if (isHovering(makeRect(78.f, 152.f, 440.f, 48.f)))
				{
					charChoice = static_cast<int>(avatarClass);
					screen = Screen::CharacterSelect;
					return;
				}
				if (isHovering(makeRect(78.f, 616.f, 240.f, 40.f)))
				{
					screen = Screen::StorySelect;
					return;
				}

				bool hitCard = false;
				for (int i = 0; i < 6; ++i)
				{
					const float x = 78.f + static_cast<float>(i % 3) * 384.f;
					const float y = 230.f + static_cast<float>(i / 3) * 182.f;
					if (isHovering(makeRect(x, y, 356.f, 156.f)))
					{
						lobbyChoice = i;
						hitCard = true;
						break;
					}
				}
				if (!hitCard) return;
			}

			if (enter || mouseLeftClicked)
			{
				if (lobbyChoice == 0) { if (gameMode == GameMode::Endless) gameMode = GameMode::Normal; screen = Screen::Map; }
				else if (lobbyChoice == 1) startEndlessMode();
				else if (lobbyChoice == 2)
				{
					if (avatarClass == AvatarClass::Princess)
					{
						audio.play(SoundEffect::Shield, 0.8f, 0.6f);
						return;
					}
					shopWeaponIndex = (shopTab == 0) ? equippedKatana : equippedBow;
					screen = Screen::WeaponShop;
				}
				else if (lobbyChoice == 3) screen = Screen::Inventory;
				else if (lobbyChoice == 4) screen = Screen::SkinShop;
				else screen = Screen::Forge;
			}
			return;
		}

		if (screen == Screen::Map)
		{
			if (mouseLeftClicked)
			{
				for (int i = 0; i < 15; ++i)
				{
					const float x = 102.f + static_cast<float>(i % 5) * 226.f;
					const float y = 172.f + static_cast<float>(i / 5) * 130.f;
					if (isHovering(makeRect(x, y, 196.f, 94.f)))
					{
						if (i + 1 <= unlockedTier) tier = i + 1;
						return;
					}
				}
				if (isHovering(makeRect(930.f, 575.f, 280.f, 50.f)))
				{
					if (gameMode == GameMode::Endless) gameMode = GameMode::Normal;
					startLevel(tier);
					return;
				}
				if (isHovering(makeRect(70.f, 575.f, 190.f, 50.f)))
				{
					screen = Screen::Lobby;
					return;
				}
				return;
			}
			if (enter) { if (gameMode == GameMode::Endless) gameMode = GameMode::Normal; startLevel(tier); return; }
			if (left) tier = std::max(1, tier - 1);
			if (right) tier = std::min(unlockedTier, tier + 1);
			if (down) tier = std::min(unlockedTier, tier + 5);
			if (up) tier = std::max(1, tier - 5);
			return;
		}

		if (screen == Screen::WeaponShop)
		{
			if (avatarClass == AvatarClass::Princess)
			{
				// No armory for the princess: any input takes her back to the lobby.
				if (enter || mouseLeftClicked) screen = Screen::Lobby;
				return;
			}
			if (left) shopWeaponIndex = (shopWeaponIndex + 4) % 5;
			if (right) shopWeaponIndex = (shopWeaponIndex + 1) % 5;
			if (up || down) shopTab = 1 - shopTab;

			bool activateWeapon = enter;
			if (mouseLeftClicked)
			{
				if (isHovering(makeRect(74.f, 134.f, 210.f, 42.f))) { shopTab = 0; return; }
				if (isHovering(makeRect(300.f, 134.f, 210.f, 42.f))) { shopTab = 1; return; }
				for (int i = 0; i < 5; ++i)
				{
					const float x = 74.f + static_cast<float>(i) * 230.f;
					if (isHovering(makeRect(x, 200.f, 212.f, 240.f)))
					{
						shopWeaponIndex = i;
						return;
					}
				}
				activateWeapon = isHovering(makeRect(350.f, 540.f, 580.f, 50.f));
				if (isHovering(makeRect(505.f, 622.f, 270.f, 44.f))) { screen = Screen::Lobby; return; }
			}

			if (activateWeapon)
			{
				const auto idx = static_cast<std::size_t>(shopWeaponIndex);
				if (shopTab == 0)
				{
					const int cost = Katanas[idx].cost;
					if (ownedKatanas[idx])
					{
						equippedKatana = shopWeaponIndex;
						audio.play(SoundEffect::Pickup, 1.1f, 0.8f);
						saveProgress();
					}
					else if (coins >= cost)
					{
						coins -= cost;
						ownedKatanas[idx] = true;
						equippedKatana = shopWeaponIndex;
						audio.play(SoundEffect::Coin, 1.f, 1.f);
						saveProgress();
					}
				}
				else
				{
					const int cost = Bows[idx].cost;
					if (ownedBows[idx])
					{
						equippedBow = shopWeaponIndex;
						audio.play(SoundEffect::Pickup, 1.1f, 0.8f);
						saveProgress();
					}
					else if (coins >= cost)
					{
						coins -= cost;
						ownedBows[idx] = true;
						equippedBow = shopWeaponIndex;
						audio.play(SoundEffect::Coin, 1.f, 1.f);
						saveProgress();
					}
				}
			}
			return;
		}

		if (screen == Screen::Inventory)
		{
			if (up || down) invTab = (invTab + 1) % 3;
			if (mouseLeftClicked)
			{
				// Switch Avatar buttons
				if (isHovering(makeRect(74.f, 152.f, 360.f, 52.f)))
				{
					avatarClass = (avatarClass == AvatarClass::Shinobi) ? AvatarClass::Marksman : AvatarClass::Shinobi;
					audio.play(SoundEffect::Pickup, 1.1f, 0.8f);
					saveProgress();
					return;
				}
				// Tabs
				if (isHovering(makeRect(470.f, 152.f, 220.f, 44.f))) { invTab = 0; return; }
				if (isHovering(makeRect(706.f, 152.f, 220.f, 44.f))) { invTab = 1; return; }
				if (isHovering(makeRect(942.f, 152.f, 220.f, 44.f))) { invTab = 2; return; }

				// Item rows (right panel)
				for (int i = 0; i < 5; ++i)
				{
					const float y = 216.f + static_cast<float>(i) * 76.f;
					if (isHovering(makeRect(470.f, y, 736.f, 66.f)))
					{
						const auto idx = static_cast<std::size_t>(i);
						if (invTab == 0 && ownedKatanas[idx])
						{
							equippedKatana = i;
							audio.play(SoundEffect::Slash, 1.1f, 0.7f);
							saveProgress();
						}
						else if (invTab == 1 && ownedBows[idx])
						{
							equippedBow = i;
							audio.play(SoundEffect::BowShot, 1.1f, 0.7f);
							saveProgress();
						}
						else if (invTab == 2 && ownedSkins[idx])
						{
							skinIndex = i;
							audio.play(SoundEffect::Pickup, 1.1f, 0.7f);
							saveProgress();
						}
						return;
					}
				}

				if (isHovering(makeRect(74.f, 616.f, 360.f, 46.f)))
				{
					screen = Screen::Lobby;
					return;
				}
			}
			return;
		}

		if (screen == Screen::SkinShop)
		{
			if (left) shopSkinIndex = (shopSkinIndex + 4) % 5;
			if (right) shopSkinIndex = (shopSkinIndex + 1) % 5;
			bool activateSkin = enter;
			if (mouseLeftClicked)
			{
				for (int i = 0; i < static_cast<int>(Skins.size()); ++i)
				{
					const float x = 270.f + static_cast<float>(i) * 145.f;
					if (isHovering(makeRect(x, 545.f, 110.f, 44.f)))
					{
						shopSkinIndex = i;
						return;
					}
				}
				activateSkin = isHovering(makeRect(350.f, 444.f, 580.f, 48.f));
				if (isHovering(makeRect(505.f, 625.f, 270.f, 42.f)))
				{
					screen = Screen::Lobby;
					return;
				}
			}
			if (activateSkin)
			{
				const auto selected = static_cast<std::size_t>(shopSkinIndex);
				const int cost = 100 + shopSkinIndex * 75;
				if (ownedSkins[selected])
				{
					skinIndex = shopSkinIndex;
					audio.play(SoundEffect::Pickup, 1.1f, 0.7f);
					saveProgress();
				}
				else if (coins >= cost)
				{
					coins -= cost;
					ownedSkins[selected] = true;
					skinIndex = shopSkinIndex;
					audio.play(SoundEffect::Coin, 1.f, 1.f);
					saveProgress();
				}
			}
			return;
		}

		if (screen == Screen::Forge)
		{
			if (left || right || up || down) forgeChoice = 1 - forgeChoice;
			bool activateUpgrade = enter;
			if (mouseLeftClicked)
			{
				if (isHovering(makeRect(180.f, 220.f, 920.f, 104.f)))
				{
					forgeChoice = 0;
					activateUpgrade = true;
				}
				else if (isHovering(makeRect(180.f, 360.f, 920.f, 104.f)))
				{
					forgeChoice = 1;
					activateUpgrade = true;
				}
				else if (isHovering(makeRect(505.f, 550.f, 270.f, 42.f)))
				{
					screen = Screen::Lobby;
					return;
				}
				else
				{
					activateUpgrade = false;
				}
			}
			if (activateUpgrade)
			{
				int& level = (avatarClass == AvatarClass::Princess)
					? (forgeChoice == 0 ? royalFocusLevel : moonBloomLevel)
					: (forgeChoice == 0 ? swordLevel : shurikenLevel);
				const int cost = upgradeCost(level);
				if (level < MaxUpgradeLevel && coins >= cost)
				{
					coins -= cost;
					++level;
					audio.play(SoundEffect::Parry, 0.9f, 0.9f);
					saveProgress();
				}
			}
			return;
		}

		if (screen == Screen::Settings)
		{
			bool activate = enter || keyJustPressed(sf::Keyboard::Key::P);
			if (mouseLeftClicked)
			{
				activate = false;
				for (int i = 0; i < 6; ++i)
				{
					const float y = 172.f + static_cast<float>(i) * 62.f;
					if (isHovering(makeRect(390.f, y, 500.f, 52.f)))
					{
						settingsChoice = i;
						activate = true;
						break;
					}
				}
			}
			if (activate)
			{
				if (settingsChoice == 0) screen = settingsReturn;
				else if (settingsChoice == 1) { audio.setSfxEnabled(!audio.isSfxEnabled()); saveProgress(); }
				else if (settingsChoice == 2) { audio.setMusicEnabled(!audio.isMusicEnabled()); saveProgress(); }
				else if (settingsChoice == 3) { fullscreen = !fullscreen; applyDisplayMode(); saveProgress(); }
				else if (settingsChoice == 4) { screen = Screen::Controls; }
				else returnToLobby();
				return;
			}
			if (up) settingsChoice = (settingsChoice + 5) % 6;
			if (down) settingsChoice = (settingsChoice + 1) % 6;
			return;
		}

		if (screen == Screen::Controls)
		{
			const bool back = enter || keyJustPressed(sf::Keyboard::Key::Escape) ||
				(mouseLeftClicked && isHovering(makeRect(78.f, 630.f, 220.f, 40.f)));
			if (back)
			{
				screen = Screen::Settings;
				settingsChoice = 4;
			}
			return;
		}

		if (screen == Screen::GameOver)
		{
			if (mouseLeftClicked && isHovering(makeRect(655.f, 455.f, 280.f, 54.f)))
			{
				returnToLobby();
				return;
			}
			if (enter || mouseLeftClicked)
			{
				if (gameMode == GameMode::Nightmare) tier = 1;
				if (gameMode == GameMode::Endless) startEndlessMode();
				else startLevel(tier);
			}
			return;
		}

		if (screen == Screen::LevelComplete || screen == Screen::Victory)
		{
			const bool hasNextLevel = (tier < 15);
			if (left) completionChoice = hasNextLevel ? 0 : 1;
			if (hasNextLevel && right) completionChoice = 1;
			if (mouseLeftClicked)
			{
				if (isHovering(makeRect(285.f, 405.f, 340.f, 64.f)) && hasNextLevel) completionChoice = 0;
				else if (isHovering(makeRect(655.f, 405.f, 340.f, 64.f))) completionChoice = 1;
				else return;
			}
			if (enter || mouseLeftClicked)
			{
				if (completionChoice == 0 && hasNextLevel) startLevel(tier + 1);
				else returnToLobby();
			}
		}
	}

	void Game::updateWeather(float dt)
	{
		const DungeonTheme& theme = Themes[static_cast<std::size_t>(std::clamp(tier - 1, 0, 14))];
		for (auto& wp : weatherParticles)
		{
			wp.phase += dt * 2.2f;
			float driftX = wp.velocity.x;
			float driftY = wp.velocity.y;
			if (theme.weather == WeatherType::Sakura || theme.weather == WeatherType::AutumnLeaves || theme.weather == WeatherType::Snow)
			{
				driftX += std::sin(wp.phase) * 28.f;
			}
			else if (theme.weather == WeatherType::Fireflies)
			{
				driftX += std::cos(wp.phase * 1.3f) * 18.f;
				driftY += std::sin(wp.phase * 1.7f) * 16.f;
			}
			wp.position.x += driftX * dt;
			wp.position.y += driftY * dt;

			if (wp.position.x < -20.f) wp.position.x = static_cast<float>(ScreenWidth) + 18.f;
			if (wp.position.x > static_cast<float>(ScreenWidth) + 20.f) wp.position.x = -18.f;
			if (wp.position.y < -20.f) wp.position.y = static_cast<float>(ScreenHeight) + 18.f;
			if (wp.position.y > static_cast<float>(ScreenHeight) + 20.f) wp.position.y = -18.f;
		}
	}

	void Game::updatePlatforms(float dt)
	{
		for (auto& plat : platforms)
		{
			plat.deltaLastFrame = {0.f, 0.f};
			if (!plat.moving) continue;
			const sf::Vector2f oldPos = plat.bounds.position;
			plat.phase += plat.moveSpeed * dt;
			plat.bounds.position.x = plat.origin.x + std::sin(plat.phase) * plat.moveRangeX;
			plat.bounds.position.y = plat.origin.y + std::cos(plat.phase) * plat.moveRangeY;
			plat.deltaLastFrame = plat.bounds.position - oldPos;
		}
	}

	void Game::updateGameplay(float dt)
	{
		levelTime += dt;
		shakeTrauma = std::max(0.f, shakeTrauma - dt * 2.2f);
		ultimateFlash = std::max(0.f, ultimateFlash - dt);

		if (hitstopTimer > 0.f)
		{
			hitstopTimer = std::max(0.f, hitstopTimer - dt);
			updateParticlesAndEffects(dt * 0.35f);
			return;
		}

		hurtTime = std::max(0.f, hurtTime - dt);
		comboResetTime = std::max(0.f, comboResetTime - dt);
		attackTime = std::max(0.f, attackTime - dt);
		throwTime = std::max(0.f, throwTime - dt);
		shieldCooldown = std::max(0.f, shieldCooldown - dt);
		shieldTime = std::max(0.f, shieldTime - dt);
		parryWindowTimer = std::max(0.f, parryWindowTimer - dt);
		dashCooldown = std::max(0.f, dashCooldown - dt);
		invulnerableTime = std::max(0.f, invulnerableTime - dt);
		dropThroughTimer = std::max(0.f, dropThroughTimer - dt);

		if (styleComboTimer > 0.f)
		{
			styleComboTimer -= dt;
			if (styleComboTimer <= 0.f) styleCombo = 0;
		}

		if (ammo < 5)
		{
			ammoRegenTimer += dt;
			const int rechargeLevel = (avatarClass == AvatarClass::Princess) ? royalFocusLevel : shurikenLevel;
			const float regenDelay = std::max(2.1f, (avatarClass == AvatarClass::Marksman ? 3.5f : 4.4f) - static_cast<float>(rechargeLevel) * 0.16f);
			if (ammoRegenTimer >= regenDelay)
			{
				ammoRegenTimer = 0.f;
				++ammo;
			}
		}
		else
		{
			ammoRegenTimer = 0.f;
		}

		updatePlatforms(dt);

		const bool left = keyDown(sf::Keyboard::Key::A) || keyDown(sf::Keyboard::Key::Left);
		const bool right = keyDown(sf::Keyboard::Key::D) || keyDown(sf::Keyboard::Key::Right);
		const bool crouchDown = keyDown(sf::Keyboard::Key::S) || keyDown(sf::Keyboard::Key::Down);
		const bool jumpDown = keyDown(sf::Keyboard::Key::Space) || keyDown(sf::Keyboard::Key::W);
		const bool jumpPressed = keyJustPressed(sf::Keyboard::Key::Space) || keyJustPressed(sf::Keyboard::Key::W);
		const bool dashPressed = keyJustPressed(sf::Keyboard::Key::LShift) || keyJustPressed(sf::Keyboard::Key::RShift) ||
			keyJustPressed(sf::Keyboard::Key::K);

		if (jumpPressed) jumpBufferTimer = 0.12f;
		else jumpBufferTimer = std::max(0.f, jumpBufferTimer - dt);

		if (grounded && crouchDown && jumpPressed)
		{
			for (const auto& plat : platforms)
			{
				if (plat.oneWay && std::abs((playerPosition.y + 62.f) - plat.bounds.position.y) < 8.f &&
					playerPosition.x + 42.f > plat.bounds.position.x && playerPosition.x + 4.f < plat.bounds.position.x + plat.bounds.size.x)
				{
					dropThroughTimer = 0.22f;
					grounded = false;
					coyoteTimer = 0.f;
					jumpBufferTimer = 0.f;
					playerPosition.y += 6.f;
					break;
				}
			}
		}

		if (dashPressed && dashCooldown <= 0.f && dashTime <= 0.f && (grounded || airDashAvailable))
		{
			if (!grounded) airDashAvailable = false;
			if (left && !right) facingRight = false;
			else if (right && !left) facingRight = true;
			dashDir = facingRight ? 1.f : -1.f;
			dashTime = 0.16f;
			dashCooldown = (avatarClass == AvatarClass::Marksman) ? 0.62f : 0.72f;
			dashAfterimageTimer = 0.f;
			invulnerableTime = std::max(invulnerableTime, 0.18f);
			playerVelocity.y = 0.f;
			audio.play(SoundEffect::Dash, 1.f, 0.9f);
			spawnBurst(playerPosition + sf::Vector2f(24.f, 34.f), Skins[static_cast<std::size_t>(skinIndex)].trail, 8, 0.85f, true);
		}

		const float worldW = activeWorldWidth();
		const float moveMaxSpeed = (avatarClass == AvatarClass::Marksman) ? 338.f : 315.f;
		const float prevX = playerPosition.x;
		if (dashTime > 0.f)
		{
			dashTime = std::max(0.f, dashTime - dt);
			playerVelocity.x = dashDir * 780.f;
			playerVelocity.y = 0.f;
			dashAfterimageTimer -= dt;
			if (dashAfterimageTimer <= 0.f)
			{
				dashAfterimageTimer = 0.032f;
				afterimages.push_back({
					{playerPosition.x + 24.f, playerPosition.y + 58.f},
					Skins[static_cast<std::size_t>(skinIndex)].trail,
					avatarClass,
					7,
					static_cast<int>((0.16f - dashTime) * 36.f) % 6,
					facingRight,
					false,
					0.22f,
					0.22f
				});
			}
		}
		else
		{
			const float targetVx = (left != right) ? (right ? moveMaxSpeed : -moveMaxSpeed) * (crouching ? 0.5f : 1.f) : 0.f;
			if (left != right) facingRight = right;
			const float accel = (targetVx != 0.f)
				? (grounded ? 2750.f : 1950.f)
				: (grounded ? 3100.f : 1200.f);
			if (playerVelocity.x < targetVx) playerVelocity.x = std::min(targetVx, playerVelocity.x + accel * dt);
			else if (playerVelocity.x > targetVx) playerVelocity.x = std::max(targetVx, playerVelocity.x - accel * dt);
		}

		playerPosition.x = std::clamp(playerPosition.x + playerVelocity.x * dt, 0.f, worldW - 46.f);

		int wallNormal = 0;
		for (const auto& plat : platforms)
		{
			if (!plat.isGround) continue;
			const sf::FloatRect body = playerHitbox();
			const bool vertOverlap = body.position.y + body.size.y > plat.bounds.position.y + 4.f &&
				body.position.y < plat.bounds.position.y + plat.bounds.size.y;
			if (!vertOverlap) continue;

			if (prevX + 42.f <= plat.bounds.position.x + 2.f && playerPosition.x + 42.f > plat.bounds.position.x)
			{
				playerPosition.x = plat.bounds.position.x - 42.f;
				playerVelocity.x = 0.f;
				wallNormal = -1;
			}
			else if (prevX + 4.f >= plat.bounds.position.x + plat.bounds.size.x - 2.f && playerPosition.x + 4.f < plat.bounds.position.x + plat.bounds.size.x)
			{
				playerPosition.x = plat.bounds.position.x + plat.bounds.size.x - 4.f;
				playerVelocity.x = 0.f;
				wallNormal = 1;
			}
		}

		playerMoving = std::abs(playerVelocity.x) > 15.f;

		const float prevBottom = playerPosition.y + 62.f;
		if (dashTime <= 0.f)
		{
			if (!jumpDown && playerVelocity.y < -190.f)
			{
				playerVelocity.y *= std::pow(0.06f, dt * 8.f);
			}
			playerVelocity.y += 1580.f * dt;
			const bool pressingWall = (wallNormal < 0 && right) || (wallNormal > 0 && left);
			if (!grounded && pressingWall && playerVelocity.y > 0.f)
			{
				playerVelocity.y = std::min(playerVelocity.y, 195.f);
			}
			if (crouchDown && !grounded)
			{
				playerVelocity.y = std::min(playerVelocity.y + 520.f * dt, 620.f);
			}
			playerPosition.y += playerVelocity.y * dt;
		}

		const bool wasGrounded = grounded;
		grounded = false;
		const Platform* standingPlatform = nullptr;
		for (const auto& plat : platforms)
		{
			if (plat.oneWay && dropThroughTimer > 0.f) continue;
			if (playerVelocity.y >= 0.f && prevBottom <= plat.bounds.position.y + 8.f &&
				playerPosition.y + 62.f >= plat.bounds.position.y &&
				playerPosition.x + 42.f > plat.bounds.position.x &&
				playerPosition.x + 4.f < plat.bounds.position.x + plat.bounds.size.x)
			{
				playerPosition.y = plat.bounds.position.y - 62.f;
				playerVelocity.y = 0.f;
				grounded = true;
				doubleJumpAvailable = true;
				airDashAvailable = true;
				standingPlatform = &plat;
			}
		}

		if (grounded && standingPlatform != nullptr)
		{
			if (!wasGrounded)
			{
				spawnBurst({playerPosition.x + 24.f, playerPosition.y + 60.f}, {195, 210, 210}, 5, 0.55f, false);
			}
			if (standingPlatform->moving)
			{
				playerPosition += standingPlatform->deltaLastFrame;
			}
			if (standingPlatform->isGround)
			{
				checkpointX = std::clamp(playerPosition.x, standingPlatform->bounds.position.x + 30.f,
					standingPlatform->bounds.position.x + standingPlatform->bounds.size.x - 60.f);
			}
			coyoteTimer = 0.11f;
		}
		else
		{
			coyoteTimer = std::max(0.f, coyoteTimer - dt);
		}

		if (playerPosition.y > ScreenHeight + 80.f)
		{
			applyDamage(tier >= 10 ? 2 : 1);
			if (hp > 0)
			{
				playerPosition = {checkpointX, GroundY - 62.f};
				playerVelocity = {0.f, 0.f};
				grounded = true;
				crouching = false;
				invulnerableTime = 1.25f;
				hurtTime = 0.85f;
				cameraX = std::clamp(playerPosition.x - 390.f, 0.f, worldW - static_cast<float>(ScreenWidth));
			}
			return;
		}

		crouching = crouchDown && grounded;

		if (jumpBufferTimer > 0.f)
		{
			if (grounded || coyoteTimer > 0.f)
			{
				playerVelocity.y = -610.f;
				grounded = false;
				coyoteTimer = 0.f;
				jumpBufferTimer = 0.f;
				audio.play(SoundEffect::Jump, 1.f, 0.9f);
				spawnBurst({playerPosition.x + 24.f, playerPosition.y + 60.f}, {210, 225, 220}, 5, 0.5f, false);
			}
			else if (wallNormal != 0)
			{
				playerVelocity.y = -600.f;
				playerVelocity.x = static_cast<float>(wallNormal) * 320.f;
				playerPosition.x += static_cast<float>(wallNormal) * 14.f;
				facingRight = (wallNormal > 0);
				jumpBufferTimer = 0.f;
				doubleJumpAvailable = true;
				airDashAvailable = true;
				audio.play(SoundEffect::Jump, 1.12f, 0.9f);
				spawnBurst({playerPosition.x + 24.f, playerPosition.y + 38.f}, Skins[static_cast<std::size_t>(skinIndex)].trail, 6, 0.7f, true);
			}
			else if (doubleJumpAvailable)
			{
				playerVelocity.y = -555.f;
				doubleJumpAvailable = false;
				jumpBufferTimer = 0.f;
				audio.play(SoundEffect::Jump, 1.18f, 0.85f);
				spawnBurst(playerPosition + sf::Vector2f(22.f, 52.f), Skins[static_cast<std::size_t>(skinIndex)].trail, 9, 0.85f, true);
			}
		}

		// Guard & Perfect Parry (F)
		if (keyJustPressed(sf::Keyboard::Key::F) && shieldCooldown <= 0.f)
		{
			shieldTime = 1.05f;
			parryWindowTimer = 0.24f;
			shieldCooldown = 3.8f;
			audio.play(SoundEffect::Shield, 1.f, 0.95f);
		}

		updateHazards(dt);
		if (screen != Screen::Playing) return;

		const WeaponDef& katana = Katanas[static_cast<std::size_t>(equippedKatana)];
		const WeaponDef& bow = Bows[static_cast<std::size_t>(equippedBow)];
		const bool primaryFire = mouseLeftClicked || keyJustPressed(sf::Keyboard::Key::J);
		const bool secondaryFire = mouseRightClicked || keyJustPressed(sf::Keyboard::Key::L);

		if (avatarClass == AvatarClass::Shinobi)
		{
			// Shadow Shinobi Primary: Equipped Katana 3-hit combo
			if (primaryFire && attackTime <= 0.04f)
			{
				comboStep = (comboResetTime > 0.f) ? (comboStep % 3 + 1) : 1;
				comboResetTime = 0.58f;
				const float baseDur = (comboStep == 3) ? 0.26f : 0.20f;
				attackDuration = baseDur / katana.speedMult;
				attackTime = attackDuration;
				const bool finisher = (comboStep == 3);
				const float baseDmg = finisher ? 2.4f : 1.25f;
				const float finalDmg = baseDmg * katana.damageMult * (1.f + static_cast<float>(swordLevel) * 0.20f);
				hitEnemiesInArc(katana.reachOrSpeed + (finisher ? 18.f : 0.f), finalDmg, finisher, katana.chillDuration, katana.multiShot);
				audio.play(SoundEffect::Slash, finisher ? 0.86f : (1.f + comboStep * 0.08f), 0.95f);
				spawnBurst(playerPosition + sf::Vector2f(facingRight ? 58.f : -12.f, 30.f),
					katana.glowColor, finisher ? 8 : 4, 0.8f, true);
			}

			// Shadow Shinobi Secondary: Shuriken Throw
			if (secondaryFire && ammo > 0)
			{
				throwTime = 0.20f;
				const float dir = facingRight ? 1.f : -1.f;
				projectiles.push_back({
					playerPosition + sf::Vector2f(facingRight ? 50.f : -6.f, 26.f),
					{dir * 660.f, 0.f},
					0.f,
					1.15f + static_cast<float>(shurikenLevel) * 0.38f,
					8.f,
					1,
					0.f,
					Skins[static_cast<std::size_t>(skinIndex)].trail,
					true,
					false,
					false,
					false,
					false,
					true
				});
				--ammo;
				audio.play(SoundEffect::Shuriken, 1.f, 0.9f);
			}
		}
		else
		{
			// Marksman Assassin Primary: Equipped Bow Precision Shot
			if (primaryFire && attackTime <= 0.03f && avatarClass == AvatarClass::Marksman)
			{
				const float baseDur = 0.36f / bow.speedMult;
				attackDuration = baseDur;
				attackTime = attackDuration;
				throwTime = baseDur;
				comboStep = 1;
				++marksmanShotCount;
				const bool isCrit = (marksmanShotCount % 4 == 0);
				firePlayerArrow(bow, 0.f, 1.f, isCrit);
				if (bow.multiShot)
				{
					firePlayerArrow(bow, -5.5f, 0.65f, false);
					firePlayerArrow(bow, 5.5f, 0.65f, false);
				}
				audio.play(SoundEffect::BowShot, isCrit ? 1.15f : 1.0f, 0.95f);
				spawnBurst(playerPosition + sf::Vector2f(facingRight ? 46.f : 2.f, 26.f), bow.glowColor, 5, 0.7f, true);
			}

			// Moon Princess Primary: a long-range Moonfire orb. No string, no arrow -
			// she charges a slow, heavy sphere of moonlight that pierces a whole line.
			if (primaryFire && attackTime <= 0.03f && avatarClass == AvatarClass::Princess)
			{
				// Royal Focus deepens the blast and quickens the cast; she never
				// needs a bow, so her magic is her only damage track.
				const float focus = static_cast<float>(royalFocusLevel);
				const float baseDur = 0.44f / (1.f + focus * 0.035f);
				attackDuration = baseDur;
				attackTime = attackDuration;
				throwTime = baseDur;
				comboStep = 1;
				++marksmanShotCount;
				const bool isCrit = (marksmanShotCount % 4 == 0);
				const float dir = facingRight ? 1.f : -1.f;
				const sf::Color orbColor = isCrit ? royal::MagicBright : royal::Magic;
				const float orbDamage = (1.9f + focus * 0.34f) * (isCrit ? 1.6f : 1.f) * playerDamageMult();
				projectiles.push_back({
					playerPosition + sf::Vector2f(facingRight ? 46.f : 0.f, 22.f),
					{dir * 520.f, 0.f},
					0.f,
					orbDamage,
					15.f,
					3 + royalFocusLevel / 4,
					0.f,
					orbColor,
					true,
					false,
					false,
					false,
					isCrit,
					true,
					true
				});
				audio.play(SoundEffect::BowShot, 0.78f, 1.28f);
				spawnBurst(playerPosition + sf::Vector2f(facingRight ? 46.f : 0.f, 22.f), orbColor, isCrit ? 12 : 7, 0.85f, true);
				spawnBurst(playerPosition + sf::Vector2f(facingRight ? 46.f : 0.f, 22.f),
					Skins[static_cast<std::size_t>(skinIndex)].trail, 4, 0.55f, true);
				if (isCrit) spawnFloatingText({playerPosition.x + 24.f, playerPosition.y - 20.f}, "FULL MOON", {255, 232, 168}, 16);
			}

			// Marksman Assassin Secondary: Kunai Close-Range Sweep + Twin Kunai Fan
			if (secondaryFire && ammo > 0)
			{
				comboStep = 2;
				attackDuration = 0.20f;
				attackTime = 0.20f;
				hitEnemiesInArc(96.f, 1.45f * (1.f + static_cast<float>(swordLevel) * 0.18f), false, 0.f, false);
				const float dir = facingRight ? 1.f : -1.f;
				for (float vy : {-55.f, 55.f})
				{
					projectiles.push_back({
						playerPosition + sf::Vector2f(facingRight ? 46.f : 2.f, 26.f),
						{dir * 680.f, vy},
						0.f,
						1.0f + static_cast<float>(shurikenLevel) * 0.28f,
						7.f,
						1,
						0.f,
						Skins[static_cast<std::size_t>(skinIndex)].trail,
						true,
						false,
						false,
						false,
						false,
						true
					});
				}
				--ammo;
				audio.play(SoundEffect::Shuriken, 1.15f, 0.9f);
			}
		}

		// Ultimate (E)
		if (keyJustPressed(sf::Keyboard::Key::E) && ultimate >= 100.f)
		{
			ultimate = 0.f;
			invulnerableTime = 1.0f;
			ultimateFlash = 0.32f;
			hitstopTimer = 0.085f;
			addShake(0.85f);
			audio.play(SoundEffect::Ultimate, 1.f, 1.15f);

			const sf::Color trailColor = (avatarClass == AvatarClass::Marksman) ? bow.glowColor
				: (avatarClass == AvatarClass::Princess ? Skins[static_cast<std::size_t>(skinIndex)].trail : katana.glowColor);
			for (int i = 0; i < 6; ++i)
			{
				afterimages.push_back({
					{playerPosition.x + 24.f + (facingRight ? 1.f : -1.f) * static_cast<float>(i) * 48.f, playerPosition.y + 58.f},
					trailColor,
					avatarClass,
					7,
					i % 6,
					facingRight,
					false,
					0.36f,
					0.36f
				});
			}

			if (avatarClass == AvatarClass::Princess)
			{
				// Moon Bloom: the flower opens around her, shredding nearby foes,
				// then she keeps double damage while the aura lasts.
				bloomAnimTimer = 1.2f;
				bloomBuffTimer = 9.f + static_cast<float>(moonBloomLevel) * 0.6f;
				const float bloomRadius = 430.f + static_cast<float>(moonBloomLevel) * 9.f;
				const sf::Vector2f bloomCenter{playerPosition.x + 24.f, playerPosition.y + 40.f};
				spawnBurst(bloomCenter, royal::Magic, 34, 1.7f, true);
				spawnBurst(bloomCenter, {255, 228, 168}, 18, 1.15f, true);
				for (auto& enemy : enemies)
				{
					if (!enemy.alive) continue;
					const float enemyCenter = enemy.position.x + (enemy.boss ? 34.f : 21.f);
					if (std::abs(enemyCenter - (playerPosition.x + 24.f)) > bloomRadius) continue;
					const float bloomDamage = 2.f * (enemy.boss
						? (7.f + static_cast<float>(moonBloomLevel) * 1.1f)
						: 999.f);
					enemy.health -= bloomDamage;
					enemy.hitFlash = 0.34f;
					enemy.stunTimer = std::max(enemy.stunTimer, enemy.boss ? 0.8f : 0.35f);
					spawnBurst(enemy.position + sf::Vector2f(24.f, 30.f), trailColor, 20, 1.5f, true);
					spawnFloatingText({enemy.position.x + 20.f, enemy.position.y - 12.f},
						"BLOOM -" + std::to_string(static_cast<int>(bloomDamage * 10.f)), trailColor, 18);
				}
				spawnFloatingText({playerPosition.x + 24.f, playerPosition.y - 26.f}, "MOON BLOOM  x2 DAMAGE!", trailColor, 20);
			}
			else if (avatarClass == AvatarClass::Marksman)
			{
				// Arrow Rain Volley Barrage across arena!
				const float dir = facingRight ? 1.f : -1.f;
				for (int i = 0; i < 14; ++i)
				{
					const float offsetX = static_cast<float>(i - 4) * 58.f * dir;
					const sf::Vector2f spawnPos{std::clamp(playerPosition.x + offsetX, 20.f, worldW - 20.f), 85.f - static_cast<float>(i % 3) * 35.f};
					projectiles.push_back({
						spawnPos,
						{dir * 190.f, 880.f},
						0.f,
						3.4f * bow.damageMult * (1.f + static_cast<float>(shurikenLevel) * 0.18f),
						8.f,
						2,
						bow.chillDuration,
						bow.glowColor,
						true,
						false,
						false,
						true,
						true,
						true
					});
				}
				spawnFloatingText({playerPosition.x + 24.f, playerPosition.y - 24.f}, "ARROW STORM!", bow.glowColor, 20);
			}
			else
			{
				for (auto& enemy : enemies)
				{
					if (!enemy.alive) continue;
					if (std::abs(enemy.position.x - playerPosition.x) < 760.f)
					{
						const float ultDmg = enemy.boss ? ((10.f + static_cast<float>(swordLevel) * 1.1f) * katana.damageMult) : 999.f;
						enemy.health -= ultDmg;
						enemy.hitFlash = 0.34f;
						enemy.stunTimer = enemy.boss ? 0.9f : 0.f;
						enemy.position.x = std::clamp(playerPosition.x + (enemy.position.x >= playerPosition.x ? 130.f : -130.f),
							enemy.patrolMinX, enemy.patrolMaxX);
						spawnBurst(enemy.position + sf::Vector2f(24.f, 30.f), trailColor, 18, 1.4f, true);
						spawnFloatingText({enemy.position.x + 20.f, enemy.position.y - 12.f},
							"PHANTOM -" + std::to_string(static_cast<int>(ultDmg * 10.f)), trailColor, 18);
					}
				}
			}
		}

		updateEnemies(dt);
		if (screen != Screen::Playing) return;

		updateProjectiles(dt);
		if (screen != Screen::Playing) return;

		updateCollectibles(dt);

		// Enemy defeat rewards + Kills Counter + Life-steal weapon perk
		for (auto& enemy : enemies)
		{
			if (!enemy.alive) continue;
			if (enemy.type == EnemyType::SkeletonBat && enemy.health <= 0.f && enemy.deathTimer > 0.f) continue;
			if (enemy.alive && (enemy.health <= 0.f || enemy.position.y > ScreenHeight + 40.f))
			{
				enemy.alive = false;
				++runKills;
				++totalKills;

				const bool hasHealPerk = (avatarClass == AvatarClass::Shinobi) ? katana.bonusHealOnKill : bow.bonusHealOnKill;
				if (hasHealPerk && (runKills % 6 == 0) && hp < healthCapacity())
				{
					++hp;
					spawnFloatingText(playerPosition + sf::Vector2f(24.f, -24.f), "+1 HP DRAIN!", {255, 130, 155}, 15);
				}

				// Coins are a long grind now: kills pay out sparingly so forge upgrades
				// and weapon unlocks stay meaningful across a full campaign.
				const int coinDrop = enemy.boss ? 18
				: (enemy.type == EnemyType::ShadowBrute ? 6 : (enemy.type == EnemyType::SkeletonBat ? 4 : 3));
				coins += coinDrop;
				ultimate = std::min(100.f, ultimate + (enemy.boss ? 22.f : 12.f));
				audio.play(SoundEffect::Coin, enemy.boss ? 0.85f : 1.08f, 0.95f);
				saveProgress();
				spawnBurst(enemy.position + sf::Vector2f(24.f, 28.f), Skins[static_cast<std::size_t>(skinIndex)].accent,
					enemy.boss ? 28 : 14, enemy.boss ? 1.5f : 1.0f, true);
				spawnFloatingText(enemy.position + sf::Vector2f(20.f, -10.f), "+" + std::to_string(coinDrop) + " COINS", {255, 222, 120}, 15);
				if (enemy.boss) addShake(0.75f);
			}
		}

		// Boss arena audio cue (Campaign)
		if (gameMode != GameMode::Endless && tier % 5 == 0)
		{
			const bool bossAlive = std::any_of(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.alive && e.boss; });
			const bool nearBoss = bossAlive && playerPosition.x > 2150.f;
			audio.setBossIntensity(nearBoss);
			if (nearBoss && !bossIntroPlayed)
			{
				bossIntroPlayed = true;
				audio.play(SoundEffect::BossWarn, 1.f, 1.f);
				addShake(0.4f);
				const char* bossName = (tier == 5) ? "IRON ONI CRUSHER" : (tier == 10 ? "PHANTOM KUNOICHI TWINS" : "DEMON SHOGUN KURO");
				spawnFloatingText({playerPosition.x + 120.f, 260.f}, bossName, {255, 130, 120}, 22);
			}
		}

		updateParticlesAndEffects(dt);

		// Smooth camera with look-ahead
		const float lookAhead = facingRight ? 75.f : -55.f;
		const float targetCameraX = std::clamp(playerPosition.x + lookAhead - 410.f, 0.f, worldW - static_cast<float>(ScreenWidth));
		cameraX = lerp(cameraX, targetCameraX, std::min(1.f, dt * 8.5f));

		const bool allDefeated = std::none_of(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.alive; });

		if (gameMode == GameMode::Endless)
		{
			const bool bossAlive = std::any_of(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.alive && e.boss; });
			audio.setBossIntensity(bossAlive);

			if (allDefeated)
			{
				if (waveCooldownTimer <= 0.f)
				{
					waveCooldownTimer = 2.2f;
					coins += currentWave * 6;
					if (currentWave > highestWave)
					{
						highestWave = currentWave;
						newWaveRecord = true;
					}
					saveProgress();
					audio.play(SoundEffect::Victory, 1.1f, 0.85f);
					spawnFloatingText({playerPosition.x + 24.f, 220.f},
						"WAVE " + std::to_string(currentWave) + " CLEARED!", {155, 255, 185}, 22);

					// Periodic wave support drops
					if (currentWave % 2 == 0)
					{
						pickups.push_back({{EndlessWorldWidth * 0.5f - 45.f, GroundY - 32.f}, PickupType::ShurikenPack, 0.f, false});
					}
					if (currentWave % 3 == 0)
					{
						pickups.push_back({{EndlessWorldWidth * 0.5f + 45.f, GroundY - 32.f}, PickupType::Heart, 1.2f, false});
					}
				}
				else
				{
					waveCooldownTimer -= dt;
					if (waveCooldownTimer <= 0.f)
					{
						++currentWave;
						if (currentWave > highestWave)
						{
							highestWave = currentWave;
							newWaveRecord = true;
							saveProgress();
						}
						enemies = LevelBuilder::spawnEndlessWave(currentWave, rng);
						if (currentWave % 5 == 0)
						{
							audio.play(SoundEffect::BossWarn, 1.f, 1.f);
							spawnFloatingText({playerPosition.x + 24.f, 230.f},
								"BOSS WAVE " + std::to_string(currentWave) + "!", {255, 125, 120}, 24);
						}
						else
						{
							spawnFloatingText({playerPosition.x + 24.f, 230.f},
								"WAVE " + std::to_string(currentWave) + " INCOMING!", {255, 224, 122}, 22);
						}
					}
				}
			}
			return;
		}

		// The final dungeon ends at the Shogun's cage, not at a portal: the
		// princess is the last thing standing between Lirux and the night.
		if (gameMode != GameMode::Endless && tier == 15 && rescuePhase == 0 && hp > 0 &&
			allDefeated && playerPosition.x > PrincessCageX - 100.f)
		{
			rescuePhase = 1;
			rescueTimer = 0.f;
			playerPosition = {PrincessCageX - 96.f, GroundY - 62.f};
			playerVelocity = {0.f, 0.f};
			facingRight = true;
			crouching = false;
			attackTime = 0.f;
			audio.setBossIntensity(false);
			audio.play(SoundEffect::BossWarn, 0.85f, 0.7f);
			coins += tier * 5;
			unlockedTier = 15;
			saveProgress();
			spawnFloatingText({PrincessCageX, GroundY - 226.f}, "THE MOON PRINCESS", {255, 196, 216}, 20);
		}

		if (rescuePhase > 0)
		{
			updatePrincessRescue(dt);
			// The cutscene holds the ninja at the cage.
			playerPosition = {PrincessCageX - 96.f, GroundY - 62.f};
			playerVelocity = {0.f, 0.f};
			invulnerableTime = std::max(invulnerableTime, 0.2f);
		}

		// Campaign level completion at Torii Gate
		if (tier != 15 && playerPosition.x > worldW - 155.f && allDefeated)
		{
			audio.setBossIntensity(false);
			audio.play(SoundEffect::Victory, 1.f, 1.f);
			coins += tier * 5;
			if (tier < 15) unlockedTier = std::max(unlockedTier, tier + 1);
			completionChoice = (tier < 15) ? 0 : 1;
			saveProgress();
			screen = Screen::LevelComplete;
		}
	}

	void Game::updatePrincessRescue(float dt)
	{
		const float cageX = PrincessCageX;
		const float cageMiddleY = GroundY - 84.f;
		const float previous = rescueTimer;
		rescueTimer += dt;

		if (rescuePhase == 1)
		{
			// The blade bites through the lock, then the bars give way.
			if (previous < 0.62f && rescueTimer >= 0.62f)
			{
				audio.play(SoundEffect::Slash, 1.05f, 1.15f);
				addShake(0.3f);
				spawnBurst({cageX, cageMiddleY}, {255, 226, 170}, 16, 1.1f, true);
			}
			if (previous < 1.05f && rescueTimer >= 1.05f)
			{
				rescuePhase = 2;
				audio.play(SoundEffect::Ultimate, 0.9f, 1.2f);
				audio.play(SoundEffect::Victory, 1.f, 1.f);
				addShake(0.5f);
				ultimateFlash = std::max(ultimateFlash, 0.3f);
				spawnBurst({cageX, cageMiddleY}, {255, 168, 212}, 36, 1.6f, true);
				spawnBurst({cageX, cageMiddleY}, {255, 236, 176}, 22, 1.15f, true);
				spawnBurst({cageX, GroundY - 18.f}, {255, 148, 198}, 14, 0.9f, true);
				spawnFloatingText({cageX - 46.f, GroundY - 214.f}, "THE PRINCESS IS FREE!", {255, 190, 222}, 23);
			}
			return;
		}

		if (rescuePhase == 2)
		{
			// Hearts drift up while the ending fades in.
			const float wave = std::fmod(rescueTimer, 0.42f);
			if (wave < dt)
			{
				spawnBurst({cageX + std::sin(rescueTimer * 2.1f) * 22.f, GroundY - 132.f},
					{255, 128, 186}, 3, 0.5f, true);
			}
			if (rescueTimer > 5.4f)
			{
				rescuePhase = 3;
				if (!princessUnlocked)
				{
					princessUnlocked = true;
					saveProgress();
				}
				endingTimer = 0.f;
				audio.setBossIntensity(false);
				audio.playEndingSong();
				screen = Screen::Ending;
			}
		}
	}

	void Game::updateHazards(float dt)
	{
		const float t = animClock.getElapsedTime().asSeconds();

		// Moving traps keep swinging and reloading even while the player is
		// invulnerable, so their rhythm never freezes.
		for (auto& hazard : hazards)
		{
			if (hazard.type == HazardType::Saw)
			{
				if (hazard.travel > 0.f)
					hazard.bounds.position.x = hazard.origin.x + std::sin(t * 1.15f + hazard.phase) * hazard.travel;
			}
			else if (hazard.type == HazardType::SwingingMace)
			{
				hazard.swingAngle = std::sin(t * 1.5f + hazard.phase) * 1.12f;
				const float headX = hazard.pivotX + std::sin(hazard.swingAngle) * hazard.chainLength;
				const float headY = hazard.pivotY + std::cos(hazard.swingAngle) * hazard.chainLength;
				hazard.bounds = makeRect(headX - 26.f, headY - 26.f, 52.f, 52.f);
			}
			else if (hazard.type == HazardType::ArrowTrap)
			{
				hazard.timer = std::max(0.f, hazard.timer - dt);
				const float trapCenterX = hazard.bounds.position.x + hazard.bounds.size.x * 0.5f;
				const float dx = (playerPosition.x + 24.f) - trapCenterX;
				const bool inFront = hazard.facingRight ? (dx > 45.f && dx < 640.f) : (dx < -45.f && dx > -640.f);
				if (inFront && hazard.timer <= 0.f && hp > 0)
				{
					hazard.timer = 2.1f;
					const float dir = hazard.facingRight ? 1.f : -1.f;
					projectiles.push_back({
						{trapCenterX + dir * 26.f, hazard.bounds.position.y + 16.f},
						{dir * 430.f, 0.f},
						0.f, 1.f, 7.f, 1, 0.f,
						{255, 186, 120},
						false, false, false, true, false, true
					});
					audio.play(SoundEffect::BowShot, 0.62f, 1.35f);
				}
			}
		}

		if (invulnerableTime > 0.f || shieldTime > 0.f || dashTime > 0.f) return;
		const sf::FloatRect playerBounds = playerHitbox();
		for (const auto& hazard : hazards)
		{
			if (hazard.type == HazardType::ArrowTrap) continue;
			const sf::FloatRect inner = makeRect(
				hazard.bounds.position.x + 5.f,
				hazard.bounds.position.y + 5.f,
				std::max(8.f, hazard.bounds.size.x - 10.f),
				std::max(8.f, hazard.bounds.size.y - 5.f)
			);
			if (!overlaps(playerBounds, inner)) continue;
			audio.play(SoundEffect::Hit, 1.f, 1.f);
			applyDamage(tier >= 10 ? 2 : 1, (playerPosition.x < hazard.bounds.position.x) ? -1.f : 1.f);
			return;
		}
	}

	void Game::updateBatEnemy(Enemy& enemy, float dt)
	{
		const sf::Vector2f hb = enemyHitboxSize(enemy);
		const float chillMult = (enemy.chillTimer > 0.f) ? 0.55f : 1.f;

		// Death: play the DIE row, tumble to the floor, then let the kill loop harvest it.
		if (enemy.health <= 0.f)
		{
			if (enemy.deathTimer == -1.f) enemy.deathTimer = 0.62f;
			enemy.deathTimer -= dt;
			if (enemy.deathTimer <= 0.f) enemy.deathTimer = -2.f;
			enemy.velocity.y += 900.f * dt;
			enemy.velocity.x *= std::pow(0.2f, dt);
			enemy.position += enemy.velocity * dt;
			if (enemy.position.y > GroundY - 14.f)
			{
				enemy.position.y = GroundY - 14.f;
				enemy.velocity.y = 0.f;
			}
			return;
		}

		const float playerCenterX = playerPosition.x + 24.f;
		const float playerCenterY = playerPosition.y + 30.f;
		const float distX = playerCenterX - (enemy.position.x + hb.x * 0.5f);
		const float distY = playerCenterY - (enemy.position.y + hb.y * 0.5f);
		const float absDistX = std::abs(distX);
		enemy.facingRight = distX >= 0.f;

		if (enemy.stunTimer > 0.f)
		{
			enemy.stunTimer = std::max(0.f, enemy.stunTimer - dt);
			enemy.velocity.y += 640.f * dt;
			enemy.position += enemy.velocity * dt;
			enemy.position.y = std::min(enemy.position.y, GroundY - hb.y);
			enemy.position.x = std::clamp(enemy.position.x, enemy.patrolMinX, enemy.patrolMaxX);
			return;
		}

		const float diveDuration = 0.42f;
		const bool diveEnded = enemy.diveTimer > 0.f && enemy.diveTimer - dt <= 0.f;
		enemy.diveTimer = std::max(0.f, enemy.diveTimer - dt);

		if (enemy.meleeWinding)
		{
			// Hover windup before the bite dive.
			enemy.telegraphTimer -= dt;
			enemy.velocity.y = std::sin(enemy.animTimer * 26.f) * 20.f;
			if (enemy.telegraphTimer <= 0.f)
			{
				enemy.meleeWinding = false;
				enemy.diveTimer = diveDuration;
				const float aimY = distY + 22.f;
				const float len = std::max(1.f, std::sqrt(distX * distX + aimY * aimY));
				const float diveSpeed = (470.f + std::min(170.f, static_cast<float>(tier) * 14.f)) * chillMult;
				enemy.velocity.x = (distX / len) * diveSpeed;
				enemy.velocity.y = (aimY / len) * diveSpeed;
				audio.play(SoundEffect::Shuriken, 0.55f, 1.5f);
			}
		}
		else if (enemy.diveTimer > 0.f)
		{
			// Committed bite dive: keep the launch velocity.
			if (diveEnded)
			{
				enemy.attackTimer = 2.3f;
				enemy.velocity.y = -60.f;
			}
		}
		else
		{
			const float hoverY = std::max(90.f, playerPosition.y - 96.f);
			const float targetY = hoverY + std::sin(enemy.animTimer * 2.4f) * 14.f;
			const float steer = std::clamp(distX / 90.f, -1.f, 1.f);
			enemy.velocity.x = lerp(enemy.velocity.x, steer * enemy.speed * 1.2f, std::min(1.f, dt * 3.2f));
			enemy.velocity.y = lerp(enemy.velocity.y, (targetY - enemy.position.y) * 1.8f, std::min(1.f, dt * 4.f));
			enemy.attackTimer = std::max(0.f, enemy.attackTimer - dt * chillMult);
			if (enemy.attackTimer <= 0.f && absDistX < 300.f && std::abs(distY) < 260.f)
			{
				enemy.meleeWinding = true;
				enemy.telegraphTimer = 0.42f;
			}
		}

		enemy.position += enemy.velocity * dt;
		enemy.position.y = std::clamp(enemy.position.y, 56.f, GroundY - 8.f);
		enemy.position.x = std::clamp(enemy.position.x, enemy.patrolMinX, enemy.patrolMaxX);

		// Bite contact
		const sf::FloatRect enemyRect = makeRect(enemy.position.x + 4.f, enemy.position.y + 4.f,
			hb.x - 8.f, hb.y - 6.f);
		if (!overlaps(playerHitbox(), enemyRect)) return;

		if (parryWindowTimer > 0.f)
		{
			triggerParry(playerPosition + sf::Vector2f(24.f, 28.f), &enemy);
			return;
		}
		if (invulnerableTime <= 0.f && shieldTime <= 0.f && dashTime <= 0.f)
		{
			const float kbDir = (playerPosition.x < enemy.position.x) ? -1.f : 1.f;
			audio.play(SoundEffect::Hit, 1.f, 1.f);
			applyDamage(1, kbDir);
			enemy.diveTimer = 0.f;
			enemy.attackTimer = 2.4f;
			enemy.velocity.y = -80.f;
		}
	}

	void Game::updateEnemies(float dt)
	{
		for (auto& enemy : enemies)
		{
			if (!enemy.alive) continue;
			enemy.animTimer += dt;
			enemy.hitFlash = std::max(0.f, enemy.hitFlash - dt);
			enemy.chillTimer = std::max(0.f, enemy.chillTimer - dt);
			const float chillMult = (enemy.chillTimer > 0.f) ? 0.55f : 1.f;

			if (enemy.type == EnemyType::SkeletonBat)
			{
				updateBatEnemy(enemy, dt);
				continue;
			}

			enemy.velocity.x *= std::pow(0.002f, dt);
			if (!enemy.grounded)
			{
				enemy.velocity.y += 1450.f * dt;
			}

			if (enemy.stunTimer > 0.f)
			{
				enemy.stunTimer = std::max(0.f, enemy.stunTimer - dt);
				enemy.position += enemy.velocity * dt;
				const float h = enemyHitboxSize(enemy).y;
				if (enemy.position.y >= GroundY - h)
				{
					enemy.position.y = GroundY - h;
					enemy.velocity.y = 0.f;
					enemy.grounded = true;
				}
				enemy.position.x = std::clamp(enemy.position.x, enemy.patrolMinX, enemy.patrolMaxX);
				continue;
			}

			const sf::Vector2f hbSize = enemyHitboxSize(enemy);
			const float hitboxW = hbSize.x;
			const float hitboxH = hbSize.y;
			const float distX = (playerPosition.x + 24.f) - (enemy.position.x + hitboxW * 0.5f);
			const float absDistX = std::abs(distX);
			enemy.facingRight = (distX >= 0.f);

			if (!enemy.boss)
			{
				if (enemy.type == EnemyType::ShurikenAcolyte)
				{
					if (enemy.meleeWinding)
					{
						enemy.telegraphTimer -= dt;
						if (enemy.telegraphTimer <= 0.f)
						{
							enemy.meleeWinding = false;
							const float speed = 340.f + static_cast<float>(tier) * 12.f;
							projectiles.push_back({
								{enemy.position.x + hitboxW * 0.5f, enemy.position.y + 24.f},
								{enemy.facingRight ? speed : -speed, 0.f},
								0.f,
								1.f,
								7.f,
								1,
								0.f,
								{255, 96, 88},
								false,
								false,
								false,
								false,
								false,
								true
							});
							audio.play(SoundEffect::Shuriken, 0.82f, 0.7f);
							enemy.attackTimer = std::max(1.2f, 2.5f - static_cast<float>(tier) * 0.06f);
						}
					}
					else
					{
						if (absDistX < 145.f)
						{
							enemy.position.x -= (distX > 0.f ? 1.f : -1.f) * enemy.speed * 0.9f * chillMult * dt;
						}
						else if (absDistX > 360.f && absDistX < 620.f)
						{
							enemy.position.x += (distX > 0.f ? 1.f : -1.f) * enemy.speed * 0.7f * chillMult * dt;
						}
						enemy.attackTimer -= dt * chillMult;
						if (enemy.attackTimer <= 0.f && absDistX < 540.f)
						{
							enemy.meleeWinding = true;
							enemy.telegraphTimer = 0.38f;
						}
					}
				}
				else
				{
					if (enemy.meleeWinding)
					{
						enemy.telegraphTimer -= dt;
						if (enemy.telegraphTimer <= 0.f)
						{
							enemy.meleeWinding = false;
							const float lungeSpeed = (enemy.type == EnemyType::ShadowBrute) ? 260.f : 340.f;
							enemy.velocity.x = (enemy.facingRight ? 1.f : -1.f) * lungeSpeed * chillMult;
							enemy.attackTimer = (enemy.type == EnemyType::ShadowBrute) ? 1.7f : 1.2f;
							if (enemy.type == EnemyType::ShadowBrute)
							{
								spawnBurst({enemy.position.x + hitboxW * 0.5f, GroundY - 4.f}, {255, 130, 90}, 8, 0.9f, true);
							}
						}
					}
					else
					{
						enemy.attackTimer = std::max(0.f, enemy.attackTimer - dt * chillMult);
						const float aggroRange = (gameMode == GameMode::Endless) ? 1600.f : 440.f;
						if (absDistX < aggroRange)
						{
							if (absDistX > (enemy.type == EnemyType::ShadowBrute ? 68.f : 56.f))
							{
								enemy.position.x += (distX > 0.f ? 1.f : -1.f) * enemy.speed * chillMult * dt;
							}
							else if (enemy.attackTimer <= 0.f)
							{
								enemy.meleeWinding = true;
								enemy.telegraphTimer = (enemy.type == EnemyType::ShadowBrute) ? 0.52f : 0.35f;
							}
						}
					}
				}
			}
			else
			{
				const bool phaseTwo = enemy.health <= enemy.maxHealth * 0.5f;
				const float phaseMult = (phaseTwo ? 1.38f : 1.0f) * chillMult;
				enemy.attackTimer = std::max(0.f, enemy.attackTimer - dt);

				switch (enemy.bossAction)
				{
				case BossAction::Chase:
				{
					if (absDistX > 165.f)
					{
						enemy.position.x += (distX > 0.f ? 1.f : -1.f) * enemy.speed * phaseMult * dt;
					}
					if (enemy.attackTimer <= 0.f && absDistX < 920.f)
					{
						enemy.attackPattern = (enemy.attackPattern + 1) % 3;
						if (enemy.attackPattern == 0)
						{
							enemy.bossAction = BossAction::TelegraphOrb;
							enemy.telegraphTimer = phaseTwo ? 0.48f : 0.72f;
						}
						else if (enemy.attackPattern == 1)
						{
							enemy.bossAction = BossAction::TelegraphDash;
							enemy.telegraphTimer = phaseTwo ? 0.45f : 0.65f;
							enemy.dashDir = (distX >= 0.f) ? 1.f : -1.f;
						}
						else
						{
							enemy.bossAction = (enemy.type == EnemyType::BossKunoichi) ? BossAction::TelegraphOrb : BossAction::TelegraphLeap;
							enemy.telegraphTimer = phaseTwo ? 0.5f : 0.72f;
						}
					}
					break;
				}
				case BossAction::TelegraphOrb:
				{
					enemy.telegraphTimer -= dt;
					if (enemy.telegraphTimer <= 0.f)
					{
						const float orbSpeed = (290.f + static_cast<float>(tier) * 12.f) * (phaseTwo ? 1.15f : 1.f);
						const float dir = enemy.facingRight ? 1.f : -1.f;
						const sf::Vector2f spawnPos{enemy.position.x + hitboxW * 0.5f, enemy.position.y + 38.f};
						projectiles.push_back({spawnPos, {dir * orbSpeed, 0.f}, 0.f, 1.f, 10.f, 1, 0.f, {255, 96, 88}, false, false, true, false, false, true});
						if (phaseTwo || enemy.type == EnemyType::BossKunoichi)
						{
							projectiles.push_back({spawnPos, {dir * orbSpeed * 0.94f, -115.f}, 0.f, 1.f, 9.f, 1, 0.f, {255, 96, 88}, false, false, true, false, false, true});
							projectiles.push_back({spawnPos, {dir * orbSpeed * 0.94f, 95.f}, 0.f, 1.f, 9.f, 1, 0.f, {255, 96, 88}, false, false, true, false, false, true});
						}
						audio.play(SoundEffect::Shuriken, 0.75f, 1.0f);
						enemy.bossAction = BossAction::Chase;
						enemy.attackTimer = std::max(0.85f, (2.3f - static_cast<float>(tier) * 0.06f) / std::max(0.5f, phaseMult));
					}
					break;
				}
				case BossAction::TelegraphDash:
				{
					enemy.telegraphTimer -= dt;
					if (enemy.telegraphTimer <= 0.f)
					{
						enemy.bossAction = BossAction::Dashing;
						enemy.telegraphTimer = 0.34f;
						audio.play(SoundEffect::Dash, 0.8f, 1.0f);
					}
					break;
				}
				case BossAction::Dashing:
				{
					enemy.telegraphTimer -= dt;
					enemy.position.x += enemy.dashDir * (490.f * phaseMult) * dt;
					if (static_cast<int>(enemy.telegraphTimer * 60.f) % 3 == 0)
					{
						spawnBurst({enemy.position.x + hitboxW * 0.5f, enemy.position.y + 44.f}, {255, 90, 95}, 2, 0.6f, true);
					}
					if (enemy.telegraphTimer <= 0.f)
					{
						enemy.bossAction = BossAction::Chase;
						enemy.attackTimer = std::max(0.95f, (2.4f - static_cast<float>(tier) * 0.06f) / std::max(0.5f, phaseMult));
					}
					break;
				}
				case BossAction::TelegraphLeap:
				{
					enemy.telegraphTimer -= dt;
					if (enemy.telegraphTimer <= 0.f)
					{
						enemy.bossAction = BossAction::Leaping;
						enemy.velocity.y = -580.f;
						enemy.velocity.x = std::clamp(distX * 1.15f, -380.f, 380.f);
						enemy.grounded = false;
						audio.play(SoundEffect::Jump, 0.72f, 1.0f);
					}
					break;
				}
				case BossAction::Leaping:
				{
					if (enemy.grounded)
					{
						addShake(0.45f);
						audio.play(SoundEffect::Hit, 0.72f, 0.9f);
						const sf::Vector2f slamPos{enemy.position.x + hitboxW * 0.5f, GroundY - 14.f};
						spawnBurst(slamPos, {255, 130, 85}, 16, 1.3f, true);
						const float waveSpeed = 300.f * phaseMult;
						projectiles.push_back({slamPos, {-waveSpeed, 0.f}, 0.f, 1.f, 10.f, 1, 0.f, {255, 96, 88}, false, false, true, false, false, true});
						projectiles.push_back({slamPos, {waveSpeed, 0.f}, 0.f, 1.f, 10.f, 1, 0.f, {255, 96, 88}, false, false, true, false, false, true});
						enemy.bossAction = BossAction::Chase;
						enemy.attackTimer = std::max(1.0f, (2.6f - static_cast<float>(tier) * 0.06f) / std::max(0.5f, phaseMult));
					}
					break;
				}
				}
			}

			enemy.position += enemy.velocity * dt;
			if (enemy.position.y >= GroundY - hitboxH)
			{
				enemy.position.y = GroundY - hitboxH;
				enemy.velocity.y = 0.f;
				enemy.grounded = true;
			}
			enemy.position.x = std::clamp(enemy.position.x, enemy.patrolMinX, enemy.patrolMaxX);

			const sf::FloatRect enemyRect = makeRect(enemy.position.x + 4.f, enemy.position.y + 4.f, hitboxW - 8.f, hitboxH - 4.f);
			if (overlaps(playerHitbox(), enemyRect))
			{
				if (parryWindowTimer > 0.f)
				{
					triggerParry(playerPosition + sf::Vector2f(24.f, 28.f), &enemy);
					continue;
				}
				if (invulnerableTime <= 0.f && shieldTime <= 0.f && dashTime <= 0.f)
				{
					const int dmg = ((gameMode != GameMode::Endless && tier >= 10) || enemy.type == EnemyType::ShadowBrute) ? 2 : 1;
					const float kbDir = (playerPosition.x < enemy.position.x) ? -1.f : 1.f;
					audio.play(SoundEffect::Hit, 1.f, 1.f);
					applyDamage(dmg, kbDir);
					if (screen != Screen::Playing) return;
				}
			}
		}
	}

	void Game::updateProjectiles(float dt)
	{
		for (auto& proj : projectiles)
		{
			if (!proj.alive) continue;
			proj.position += proj.velocity * dt;
			proj.rotation += 720.f * dt;

			if (!proj.fromPlayer)
			{
				const float distToPlayer = std::hypot(proj.position.x - (playerPosition.x + 24.f),
					proj.position.y - (playerPosition.y + 30.f));
				if (parryWindowTimer > 0.f && distToPlayer < 72.f)
				{
					proj.fromPlayer = true;
					proj.parried = true;
					proj.velocity *= -2.0f;
					proj.damage = std::max(2.8f, proj.damage * 2.5f + static_cast<float>(swordLevel) * 0.5f);
					triggerParry(proj.position, nullptr);
					continue;
				}
				if (shieldTime > 0.f && distToPlayer < 64.f)
				{
					proj.fromPlayer = true;
					proj.velocity *= -1.15f;
					audio.play(SoundEffect::Shield, 1.1f, 0.85f);
					spawnBurst(proj.position, Skins[static_cast<std::size_t>(skinIndex)].accent, 5, 0.8f, true);
					continue;
				}
			}

			if (proj.fromPlayer)
			{
				for (auto& enemy : enemies)
				{
					if (!enemy.alive || enemy.hitFlash > 0.16f) continue; // avoid multi-hitting same enemy on same pierce frame
					const float hitW = enemy.boss ? 44.f : 28.f;
					const float hitH = enemy.boss ? 54.f : 38.f;
					const float centerX = enemy.position.x + (enemy.boss ? 34.f : 21.f);
					const float centerY = enemy.position.y + (enemy.boss ? 44.f : 27.f);
					if (std::abs(centerX - proj.position.x) < hitW && std::abs(centerY - proj.position.y) < hitH)
					{
						enemy.health -= proj.damage;
						enemy.hitFlash = 0.22f;
						if (proj.chillDuration > 0.f) enemy.chillTimer = std::max(enemy.chillTimer, proj.chillDuration);
						--proj.pierceLeft;
						if (proj.pierceLeft <= 0) proj.alive = false;

						ultimate = std::min(100.f, ultimate + (enemy.boss ? 7.f : 14.f));
						++styleCombo;
						styleComboTimer = 2.8f;
						audio.play(SoundEffect::EnemyHit, proj.parried || proj.isCrit ? 1.25f : 1.1f, 0.8f);
						spawnBurst(proj.position, proj.parried || proj.isCrit ? sf::Color(255, 224, 110) : proj.tintColor,
							proj.parried || proj.isCrit ? 10 : 5, 1.f, true);
						const int dmgNum = std::max(1, static_cast<int>(std::round(proj.damage * 10.f)));
						spawnFloatingText(proj.position + sf::Vector2f(0.f, -12.f),
							(proj.isCrit ? "CRIT " : "") + std::to_string(dmgNum),
							proj.parried || proj.isCrit ? sf::Color(255, 224, 110) : sf::Color(220, 245, 240),
							proj.isCrit ? 16 : 13);
						if (!proj.alive) break;
					}
				}
			}
			else if (dashTime <= 0.f && invulnerableTime <= 0.f && shieldTime <= 0.f &&
				overlaps(playerHitbox(), makeRect(proj.position.x - proj.radius, proj.position.y - proj.radius, proj.radius * 2.f, proj.radius * 2.f)))
			{
				const float kbDir = (proj.velocity.x >= 0.f) ? 1.f : -1.f;
				proj.alive = false;
				audio.play(SoundEffect::Hit, 1.f, 1.f);
				applyDamage((gameMode != GameMode::Endless && tier >= 10) ? 2 : 1, kbDir);
				if (screen != Screen::Playing) return;
			}

			if (proj.position.x < cameraX - 180.f || proj.position.x > cameraX + ScreenWidth + 180.f ||
				proj.position.y < -140.f || proj.position.y > ScreenHeight + 140.f)
			{
				proj.alive = false;
			}
		}

		projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
			[](const Projectile& p) { return !p.alive; }), projectiles.end());
	}

	void Game::updateCollectibles(float dt)
	{
		const sf::FloatRect playerBounds = playerHitbox();

		for (auto& coin : levelCoins)
		{
			if (coin.collected)
			{
				if (coin.collectAnimTimer >= 0.f)
				{
					coin.collectAnimTimer += dt;
					if (coin.collectAnimTimer > 0.42f) coin.collectAnimTimer = -1.f;
				}
				continue;
			}
			if (overlaps(playerBounds, makeRect(coin.position.x - 18.f, coin.position.y - 18.f, 36.f, 36.f)))
			{
				coin.collected = true;
				coin.collectAnimTimer = 0.f;
				++coins;
				audio.play(SoundEffect::Coin, 1.05f, 0.85f);
				spawnFloatingText(coin.position + sf::Vector2f(0.f, -14.f), "+1", {255, 224, 130}, 13);
				saveProgress();
			}
		}

		for (auto& pickup : pickups)
		{
			if (pickup.collected) continue;
			if (!overlaps(playerBounds, makeRect(pickup.position.x - 16.f, pickup.position.y - 16.f, 32.f, 32.f))) continue;
			pickup.collected = true;
			audio.play(SoundEffect::Pickup, 1.f, 0.95f);

			if (pickup.type == PickupType::Heart)
			{
				if (hp < healthCapacity())
				{
					hp = std::min(healthCapacity(), hp + 1);
					spawnFloatingText(pickup.position + sf::Vector2f(0.f, -16.f), "+1 HEART", {255, 118, 128}, 15);
				}
				else
				{
					coins += 5;
					spawnFloatingText(pickup.position + sf::Vector2f(0.f, -16.f), "+5 COINS", {255, 224, 130}, 14);
				}
				spawnBurst(pickup.position, {255, 110, 125}, 10, 0.9f, true);
			}
			else if (pickup.type == PickupType::ShurikenPack)
			{
				ammo = std::min(5, ammo + 3);
				spawnFloatingText(pickup.position + sf::Vector2f(0.f, -16.f), "+3 SHURIKEN", {160, 235, 255}, 15);
				spawnBurst(pickup.position, {160, 235, 255}, 10, 0.9f, true);
			}
			else
			{
				ultimate = std::min(100.f, ultimate + 30.f);
				spawnFloatingText(pickup.position + sf::Vector2f(0.f, -16.f), "+30% CHAKRA", Skins[static_cast<std::size_t>(skinIndex)].trail, 15);
				spawnBurst(pickup.position, Skins[static_cast<std::size_t>(skinIndex)].trail, 12, 1.f, true);
			}
		}

		for (auto& cp : checkpoints)
		{
			if (cp.activated) continue;
			if (overlaps(playerBounds, makeRect(cp.position.x - 24.f, cp.position.y - 72.f, 48.f, 72.f)))
			{
				cp.activated = true;
				checkpointX = cp.position.x;
				if (gameMode == GameMode::Normal && hp < healthCapacity()) ++hp;
				ammo = std::min(5, ammo + 2);
				audio.play(SoundEffect::Pickup, 1.15f, 1.f);
				spawnBurst({cp.position.x, cp.position.y - 44.f}, Skins[static_cast<std::size_t>(skinIndex)].trail, 16, 1.1f, true);
				spawnFloatingText({cp.position.x, cp.position.y - 74.f}, "SHRINE CHECKPOINT!", Skins[static_cast<std::size_t>(skinIndex)].accent, 16);
			}
		}
	}

	void Game::updateParticlesAndEffects(float dt)
	{
		bloomBuffTimer = std::max(0.f, bloomBuffTimer - dt);
		bloomAnimTimer = std::max(0.f, bloomAnimTimer - dt);

		for (auto& p : particles)
		{
			p.position += p.velocity * dt;
			p.velocity.y += p.gravity * dt;
			p.life -= dt;
		}
		particles.erase(std::remove_if(particles.begin(), particles.end(),
			[](const Particle& p) { return p.life <= 0.f; }), particles.end());

		for (auto& ghost : afterimages)
		{
			ghost.life -= dt;
		}
		afterimages.erase(std::remove_if(afterimages.begin(), afterimages.end(),
			[](const Afterimage& g) { return g.life <= 0.f; }), afterimages.end());

		for (auto& ft : floatingTexts)
		{
			ft.position += ft.velocity * dt;
			ft.velocity.y *= std::pow(0.25f, dt);
			ft.life -= dt;
		}
		floatingTexts.erase(std::remove_if(floatingTexts.begin(), floatingTexts.end(),
			[](const FloatingText& ft) { return ft.life <= 0.f; }), floatingTexts.end());
	}
}
