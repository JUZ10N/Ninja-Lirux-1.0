#pragma once

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace ninja_lirux
{
	constexpr unsigned ScreenWidth = 1280;
	constexpr unsigned ScreenHeight = 720;
	constexpr float GroundY = 620.f;
	constexpr float WorldWidth = 2480.f;

	struct Skin
	{
		const char* name;
		sf::Color suit;
		sf::Color accent;
		sf::Color trail;
	};

	inline const std::array<Skin, 5> Skins{{
		{"MIDNIGHT SHADOW", {24, 31, 48}, {76, 222, 221}, {98, 242, 231}},
		{"BLOOD-MOON", {65, 24, 37}, {246, 78, 91}, {255, 113, 120}},
		{"JADE WIND", {24, 57, 48}, {112, 227, 155}, {150, 255, 180}},
		{"CYBER-LIRUX", {67, 52, 30}, {255, 207, 87}, {255, 224, 120}},
		{"FROST SPIRIT", {39, 51, 72}, {147, 205, 255}, {192, 230, 255}}
	}};

	inline const std::array<const char*, 15> DungeonNames{{
		"BAMBOO FOREST", "MISTY KOI FALLS", "SAKURA SHRINE", "LANTERN VILLAGE", "RAINY PAGODA",
		"MOSSY CAVERN", "AUTUMN VALLEY", "HAUNTED TORII", "SNOWSTORM PASS", "OBSIDIAN GATE",
		"SKY TEMPLE", "BURNING DOJO", "CRYSTAL GORGE", "SHADOW BRIDGE", "SHOGUN CITADEL"
	}};

	inline const std::array<sf::Color, 15> SkyColors{{
		{24, 51, 58}, {29, 55, 75}, {68, 43, 74}, {55, 43, 61}, {32, 46, 65},
		{29, 45, 50}, {78, 49, 39}, {35, 44, 49}, {43, 61, 83}, {38, 35, 47},
		{61, 76, 106}, {83, 43, 36}, {45, 40, 77}, {32, 31, 53}, {79, 35, 44}
	}};

	struct Enemy
	{
		sf::Vector2f position;
		float health = 2.f;
		float maxHealth = 2.f;
		float speed = 62.f;
		float hitFlash = 0.f;
		float attackTimer = 0.f;
		bool boss = false;
		bool alive = true;
	};

	struct Projectile
	{
		sf::Vector2f position;
		float velocity = 0.f;
		bool fromPlayer = true;
		bool alive = true;
		float damage = 1.f;
	};

	struct Particle
	{
		sf::Vector2f position;
		sf::Vector2f velocity;
		sf::Color color;
		float life = 0.45f;
	};

	enum class Screen { Title, StorySelect, StoryIntro, Lobby, Map, SkinShop, Forge, Playing, Settings, GameOver, Victory };
	enum class SoundEffect { Jump, Slash, Shuriken, Shield, Hit, Coin, Ultimate, Count };

	inline sf::FloatRect makeRect(float x, float y, float width, float height)
	{
		return sf::FloatRect({x, y}, {width, height});
	}

	inline bool overlaps(const sf::FloatRect& a, const sf::FloatRect& b)
	{
		return a.position.x < b.position.x + b.size.x && a.position.x + a.size.x > b.position.x &&
			a.position.y < b.position.y + b.size.y && a.position.y + a.size.y > b.position.y;
	}

	inline void drawRect(sf::RenderWindow& window, sf::Vector2f position, sf::Vector2f size, sf::Color color)
	{
		sf::RectangleShape shape(size);
		shape.setPosition(position);
		shape.setFillColor(color);
		window.draw(shape);
	}

	inline void drawText(sf::RenderWindow& window, const sf::Font& font, const std::string& value,
		unsigned size, sf::Vector2f position, sf::Color color = {232, 241, 238})
	{
		sf::Text text(font, value, size);
		text.setFillColor(color);
		text.setPosition(position);
		window.draw(text);
	}

	class Game
	{
	public:
		Game(sf::RenderWindow& renderWindow, const sf::Font& gameFont) : window(renderWindow), font(gameFont)
		{
			initializeAudio();
			loadProgress();
		}

		~Game() { saveProgress(); }

		void run()
		{
			while (window.isOpen())
			{
				const float dt = std::min(clock.restart().asSeconds(), 0.033f);
				pollEvents();
				update(dt);
				render();
			}
		}

	private:
		sf::RenderWindow& window;
		const sf::Font& font;
		sf::Clock clock;
		Screen screen = Screen::Title;
		Screen settingsReturn = Screen::Lobby;
		int skinIndex = 0;
		int storyIndex = 0;
		int lobbyChoice = 0;
		int shopSkinIndex = 1;
		int forgeChoice = 0;
		int settingsChoice = 0;
		int swordLevel = 0;
		int shurikenLevel = 0;
		std::array<bool, 5> ownedSkins{{true, false, false, false, false}};
		int tier = 1;
		int unlockedTier = 1;
		int coins = 0;
		int hp = 5;
		int ammo = 5;
		int combo = 0;
		float ultimate = 0.f;
		float shieldCooldown = 0.f;
		float shieldTime = 0.f;
		float attackTime = 0.f;
		float hurtTime = 0.f;
		float comboTime = 0.f;
		float invulnerableTime = 0.f;
		float cameraX = 0.f;
		float playerYVelocity = 0.f;
		float bossTelegraph = 0.f;
		float ultimateFlash = 0.f;
		bool facingRight = true;
		bool grounded = false;
		bool doubleJumpAvailable = true;
		bool shieldWasPressed = false;
		bool attackWasPressed = false;
		bool shurikenWasPressed = false;
		bool ultimateWasPressed = false;
		bool jumpWasPressed = false;
		bool leftWasPressed = false;
		bool rightWasPressed = false;
		bool enterWasPressed = false;
		bool mouseWasPressed = false;
		bool pWasPressed = false;
		bool bossAttacking = false;
		bool sfxEnabled = true;
		bool musicEnabled = true;
		bool saveWarning = false;
		std::vector<std::unique_ptr<sf::SoundBuffer>> soundBuffers;
		std::array<std::unique_ptr<sf::Sound>, static_cast<std::size_t>(SoundEffect::Count)> sounds{};
		std::unique_ptr<sf::SoundBuffer> musicBuffer;
		std::unique_ptr<sf::Sound> musicSound;
		sf::Vector2f playerPosition{100.f, GroundY - 62.f};
		std::vector<sf::FloatRect> platforms;
		std::vector<Enemy> enemies;
		std::vector<Projectile> projectiles;
		std::vector<Particle> particles;

		bool keyDown(sf::Keyboard::Key key) const { return sf::Keyboard::isKeyPressed(key); }

		bool pressed(sf::Keyboard::Key key, bool& previous)
		{
			const bool current = keyDown(key);
			const bool result = current && !previous;
			previous = current;
			return result;
		}

		void initializeAudio()
		{
			constexpr unsigned sampleRate = 22050;
			const std::vector<sf::SoundChannel> monoChannel{{sf::SoundChannel::Mono}};
			for (std::size_t effect = 0; effect < sounds.size(); ++effect)
			{
				const float duration = effect == static_cast<std::size_t>(SoundEffect::Ultimate) ? 0.8f : 0.19f;
				const std::size_t count = static_cast<std::size_t>(sampleRate * duration);
				std::vector<std::int16_t> samples(count);
				const float baseFrequency = 240.f + static_cast<float>(effect) * 105.f;
				for (std::size_t i = 0; i < count; ++i)
				{
					const float t = static_cast<float>(i) / static_cast<float>(sampleRate);
					const float progress = static_cast<float>(i) / static_cast<float>(count);
					const float envelope = (1.f - progress) * (effect == static_cast<std::size_t>(SoundEffect::Ultimate) ? 0.42f : 0.28f);
					const float sweep = baseFrequency * (1.f - progress * (effect == static_cast<std::size_t>(SoundEffect::Ultimate) ? 0.76f : 0.38f));
					const float wave = std::sin(6.2831853f * sweep * t) + 0.28f * std::sin(6.2831853f * sweep * 2.f * t);
					samples[i] = static_cast<std::int16_t>(std::clamp(wave * envelope, -1.f, 1.f) * 32767.f);
				}
				auto buffer = std::make_unique<sf::SoundBuffer>();
				if (buffer->loadFromSamples(samples.data(), samples.size(), 1, sampleRate, monoChannel))
				{
					soundBuffers.push_back(std::move(buffer));
					sounds[effect] = std::make_unique<sf::Sound>(*soundBuffers.back());
				}
			}

			constexpr unsigned musicRate = 11025;
			std::vector<std::int16_t> musicSamples(musicRate * 4);
			for (std::size_t i = 0; i < musicSamples.size(); ++i)
			{
				const float t = static_cast<float>(i) / static_cast<float>(musicRate);
				const float fade = std::min(1.f, std::min(t * 3.f, (4.f - t) * 3.f));
				const float drone = std::sin(6.2831853f * 110.f * t) + 0.45f * std::sin(6.2831853f * 164.81f * t);
				musicSamples[i] = static_cast<std::int16_t>(drone * fade * 0.035f * 32767.f);
			}
			musicBuffer = std::make_unique<sf::SoundBuffer>();
			if (musicBuffer->loadFromSamples(musicSamples.data(), musicSamples.size(), 1, musicRate, monoChannel))
			{
				musicSound = std::make_unique<sf::Sound>(*musicBuffer);
				musicSound->setLooping(true);
				musicSound->setVolume(0.f);
				musicSound->play();
			}
		}

		void playSound(SoundEffect effect)
		{
			const std::size_t index = static_cast<std::size_t>(effect);
			if (sfxEnabled && index < sounds.size() && sounds[index])
			{
				sounds[index]->setVolume(55.f);
				sounds[index]->play();
			}
		}

		void updateMusicVolume()
		{
			if (!musicSound) return;
			musicSound->setVolume(musicEnabled ? 20.f : 0.f);
		}

		void saveProgress()
		{
			std::ofstream save("NinjaLirux.save", std::ios::trunc);
			if (!save)
			{
				saveWarning = true;
				return;
			}
			save << coins << ' ' << unlockedTier << ' ' << skinIndex << ' ' << swordLevel << ' ' << shurikenLevel;
			for (bool owned : ownedSkins) save << ' ' << owned;
			save << '\\n';
			saveWarning = !save.good();
		}

		void loadProgress()
		{
			std::ifstream save("NinjaLirux.save");
			if (!save) return;
			int savedCoins = 0, savedTier = 1, savedSkin = 0, savedSword = 0, savedShuriken = 0;
			std::array<bool, 5> savedOwned{{true, false, false, false, false}};
			if (!(save >> savedCoins >> savedTier >> savedSkin >> savedSword >> savedShuriken)) return;
			for (auto& owned : savedOwned)
			{
				int value = 0;
				if (!(save >> value)) return;
				owned = value != 0;
			}
			coins = std::max(0, savedCoins);
			unlockedTier = std::clamp(savedTier, 1, 15);
			swordLevel = std::clamp(savedSword, 0, 5);
			shurikenLevel = std::clamp(savedShuriken, 0, 5);
			ownedSkins = savedOwned;
			ownedSkins[0] = true;
			skinIndex = std::clamp(savedSkin, 0, 4);
			if (!ownedSkins[static_cast<std::size_t>(skinIndex)]) skinIndex = 0;
		}

		void pollEvents()
		{
			while (const std::optional event = window.pollEvent())
			{
				if (event->is<sf::Event::Closed>()) window.close();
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
						if (settingsReturn == Screen::Playing) screen = Screen::Playing;
						else screen = Screen::Lobby;
					}
					else if (screen != Screen::Title) returnToLobby();
				}
			}
		}

		void returnToLobby()
		{
			enemies.clear();
			projectiles.clear();
			particles.clear();
			platforms.clear();
			playerPosition = {90.f, GroundY - 62.f};
			cameraX = 0.f;
			screen = Screen::Lobby;
			saveProgress();
		}

		void startLevel(int level)
		{
			tier = std::clamp(level, 1, 15);
			screen = Screen::Playing;
			playerPosition = {90.f, GroundY - 62.f};
			playerYVelocity = 0.f;
			hp = 5;
			ammo = 5;
			ultimate = 0.f;
			shieldCooldown = shieldTime = attackTime = hurtTime = comboTime = invulnerableTime = ultimateFlash = 0.f;
			cameraX = 0.f;
			bossAttacking = false;
			bossTelegraph = 0.f;
			platforms.clear();
			enemies.clear();
			projectiles.clear();
			particles.clear();
			platforms.emplace_back(makeRect(0.f, GroundY, WorldWidth, 140.f));
			platforms.emplace_back(makeRect(390.f, 500.f, 175.f, 22.f));
			platforms.emplace_back(makeRect(715.f, 423.f, 185.f, 22.f));
			platforms.emplace_back(makeRect(1035.f, 505.f, 185.f, 22.f));
			platforms.emplace_back(makeRect(1390.f, 440.f, 190.f, 22.f));
			platforms.emplace_back(makeRect(1745.f, 505.f, 200.f, 22.f));
			platforms.emplace_back(makeRect(2070.f, 425.f, 190.f, 22.f));

			const bool bossLevel = tier % 5 == 0;
			const int ordinaryEnemies = bossLevel ? 1 : std::min(2 + tier / 4, 5);
			for (int i = 0; i < ordinaryEnemies; ++i)
			{
				const float x = 520.f + static_cast<float>(i) * (bossLevel ? 1.f : 390.f);
				const float health = 2.f + static_cast<float>(tier) * 0.9f;
				enemies.push_back({{x, GroundY - 54.f}, health, health, 48.f + static_cast<float>(tier) * 5.f, 0.f, 0.f, false, true});
			}
			if (bossLevel)
			{
				const float health = 14.f + static_cast<float>(tier) * 3.f;
				const float attackInterval = std::max(1.15f, 3.1f - static_cast<float>(tier) * 0.09f);
				enemies.push_back({{1970.f, GroundY - 90.f}, health, health, 34.f + static_cast<float>(tier) * 2.f, 0.f, attackInterval, true, true});
				if (tier == 10)
					enemies.push_back({{2070.f, GroundY - 90.f}, health, health, 42.f + static_cast<float>(tier), 0.f, attackInterval * 0.8f, true, true});
			}
		}

		void update(float dt)
		{
			const bool enterPressed = pressed(sf::Keyboard::Key::Enter, enterWasPressed);
			const bool mousePressed = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
			const bool click = mousePressed && !mouseWasPressed;
			mouseWasPressed = mousePressed;
			const bool pPressed = pressed(sf::Keyboard::Key::P, pWasPressed);
			if (pPressed && (screen == Screen::Playing || screen == Screen::Lobby))
			{
				settingsReturn = screen;
				settingsChoice = 0;
				screen = Screen::Settings;
				return;
			}

			if (screen == Screen::Title)
			{
				if (enterPressed || click) screen = Screen::StorySelect;
				return;
			}
			if (screen == Screen::StorySelect)
			{
				if (pressed(sf::Keyboard::Key::A, leftWasPressed) || pressed(sf::Keyboard::Key::Left, rightWasPressed)) storyIndex = (storyIndex + 2) % 3;
				if (pressed(sf::Keyboard::Key::D, jumpWasPressed) || pressed(sf::Keyboard::Key::Right, ultimateWasPressed)) storyIndex = (storyIndex + 1) % 3;
				if (enterPressed || click) screen = Screen::StoryIntro;
				return;
			}
			if (screen == Screen::StoryIntro)
			{
				if (enterPressed || click) screen = Screen::Lobby;
				return;
			}
			if (screen == Screen::Lobby)
			{
				if (pressed(sf::Keyboard::Key::A, leftWasPressed) || pressed(sf::Keyboard::Key::Left, rightWasPressed)) lobbyChoice = (lobbyChoice + 2) % 3;
				if (pressed(sf::Keyboard::Key::D, jumpWasPressed) || pressed(sf::Keyboard::Key::Right, ultimateWasPressed)) lobbyChoice = (lobbyChoice + 1) % 3;
				if (enterPressed || click)
				{
					if (lobbyChoice == 0) screen = Screen::Map;
					else if (lobbyChoice == 1) screen = Screen::SkinShop;
					else screen = Screen::Forge;
				}
				return;
			}
			if (screen == Screen::Map)
			{
				if (enterPressed || click) { startLevel(tier); return; }
				if (pressed(sf::Keyboard::Key::A, leftWasPressed) || pressed(sf::Keyboard::Key::Left, rightWasPressed)) tier = std::max(1, tier - 1);
				if (pressed(sf::Keyboard::Key::D, jumpWasPressed) || pressed(sf::Keyboard::Key::Right, ultimateWasPressed)) tier = std::min(unlockedTier, tier + 1);
				if (pressed(sf::Keyboard::Key::S, shieldWasPressed) || pressed(sf::Keyboard::Key::Down, attackWasPressed)) tier = std::min(unlockedTier, tier + 5);
				if (pressed(sf::Keyboard::Key::W, shurikenWasPressed) || pressed(sf::Keyboard::Key::Up, enterWasPressed)) tier = std::max(1, tier - 5);
				return;
			}
			if (screen == Screen::SkinShop)
			{
				if (pressed(sf::Keyboard::Key::A, leftWasPressed) || pressed(sf::Keyboard::Key::Left, rightWasPressed)) shopSkinIndex = (shopSkinIndex + 4) % 5;
				if (pressed(sf::Keyboard::Key::D, jumpWasPressed) || pressed(sf::Keyboard::Key::Right, ultimateWasPressed)) shopSkinIndex = (shopSkinIndex + 1) % 5;
				if (enterPressed || click)
				{
					const std::size_t selected = static_cast<std::size_t>(shopSkinIndex);
					const int cost = 100 + shopSkinIndex * 75;
					if (ownedSkins[selected])
					{
						skinIndex = shopSkinIndex;
						saveProgress();
					}
					else if (coins >= cost)
					{
						coins -= cost;
						ownedSkins[selected] = true;
						skinIndex = shopSkinIndex;
						playSound(SoundEffect::Coin);
						saveProgress();
					}
				}
				if (pressed(sf::Keyboard::Key::Escape, enterWasPressed)) screen = Screen::Lobby;
				return;
			}
			if (screen == Screen::Forge)
			{
				if (pressed(sf::Keyboard::Key::A, leftWasPressed) || pressed(sf::Keyboard::Key::Left, rightWasPressed)) forgeChoice = (forgeChoice + 1) % 2;
				if (pressed(sf::Keyboard::Key::D, jumpWasPressed) || pressed(sf::Keyboard::Key::Right, ultimateWasPressed)) forgeChoice = (forgeChoice + 1) % 2;
				if (enterPressed || click)
				{
					int& level = forgeChoice == 0 ? swordLevel : shurikenLevel;
					const int cost = 100 + level * 100;
					if (level < 5 && coins >= cost)
					{
						coins -= cost;
						++level;
						playSound(SoundEffect::Coin);
						saveProgress();
					}
				}
				if (pressed(sf::Keyboard::Key::Escape, enterWasPressed)) screen = Screen::Lobby;
				return;
			}
			if (screen == Screen::Settings)
			{
				if (pPressed || enterPressed || click)
				{
					if (settingsChoice == 0) screen = settingsReturn;
					else if (settingsChoice == 1) sfxEnabled = !sfxEnabled;
					else if (settingsChoice == 2) { musicEnabled = !musicEnabled; updateMusicVolume(); }
					else returnToLobby();
					return;
				}
				if (pressed(sf::Keyboard::Key::W, leftWasPressed) || pressed(sf::Keyboard::Key::Up, rightWasPressed)) settingsChoice = (settingsChoice + 3) % 4;
				if (pressed(sf::Keyboard::Key::S, jumpWasPressed) || pressed(sf::Keyboard::Key::Down, ultimateWasPressed)) settingsChoice = (settingsChoice + 1) % 4;
				return;
			}
			if (screen == Screen::GameOver || screen == Screen::Victory)
			{
				if (enterPressed || click)
				{
					if (screen == Screen::GameOver) startLevel(tier);
					else returnToLobby();
				}
				return;
			}
			updateGameplay(dt);
		}

		void updateGameplay(float dt)
		{
			const bool left = keyDown(sf::Keyboard::Key::A) || keyDown(sf::Keyboard::Key::Left);
			const bool right = keyDown(sf::Keyboard::Key::D) || keyDown(sf::Keyboard::Key::Right);
			const bool jumpDown = keyDown(sf::Keyboard::Key::Space) || keyDown(sf::Keyboard::Key::W);
			const bool jumpPressed = jumpDown && !jumpWasPressed;
			jumpWasPressed = jumpDown;

			const float previousX = playerPosition.x;
			if (left != right)
			{
				facingRight = right;
				playerPosition.x += (right ? 275.f : -275.f) * dt;
			}
			playerPosition.x = std::clamp(playerPosition.x, 0.f, WorldWidth - 46.f);
			int wallNormal = 0;
			for (const auto& platform : platforms)
			{
				const bool verticalOverlap = playerPosition.y + 58.f > platform.position.y &&
					playerPosition.y + 4.f < platform.position.y + platform.size.y;
					if (!verticalOverlap) continue;
				if (right && previousX + 42.f <= platform.position.x && playerPosition.x + 42.f > platform.position.x)
				{
					playerPosition.x = platform.position.x - 42.f;
					wallNormal = -1;
				}
				else if (left && previousX + 4.f >= platform.position.x + platform.size.x && playerPosition.x + 4.f < platform.position.x + platform.size.x)
				{
					playerPosition.x = platform.position.x + platform.size.x - 4.f;
					wallNormal = 1;
				}
			}
			const float previousBottom = playerPosition.y + 62.f;
			playerYVelocity += 1550.f * dt;
			const bool pressingWall = (wallNormal < 0 && right) || (wallNormal > 0 && left);
			if (!grounded && pressingWall && playerYVelocity > 0.f) playerYVelocity = std::min(playerYVelocity, 220.f);
			if (keyDown(sf::Keyboard::Key::S) && !grounded) playerYVelocity = std::min(playerYVelocity, 280.f);
			playerPosition.y += playerYVelocity * dt;
			grounded = false;
			for (const auto& platform : platforms)
			{
				if (playerYVelocity >= 0.f && previousBottom <= platform.position.y + 5.f &&
					playerPosition.y + 62.f >= platform.position.y &&
					playerPosition.x + 42.f > platform.position.x && playerPosition.x + 4.f < platform.position.x + platform.size.x)
				{
					playerPosition.y = platform.position.y - 62.f;
					playerYVelocity = 0.f;
					grounded = true;
					doubleJumpAvailable = true;
				}
			}
			if (jumpPressed)
			{
				if (grounded)
				{
					playerYVelocity = -590.f;
					grounded = false;
					playSound(SoundEffect::Jump);
				}
				else if (wallNormal != 0)
				{
					playerYVelocity = -590.f;
					playerPosition.x += static_cast<float>(wallNormal) * 32.f;
					facingRight = wallNormal > 0;
					playSound(SoundEffect::Jump);
					doubleJumpAvailable = true;
				}
				else if (doubleJumpAvailable)
				{
					playerYVelocity = -535.f;
					doubleJumpAvailable = false;
					burst(playerPosition + sf::Vector2f(20.f, 42.f), Skins[skinIndex].trail, 7);
				}
			}

			hurtTime = std::max(0.f, hurtTime - dt);
			ultimateFlash = std::max(0.f, ultimateFlash - dt);
			comboTime = std::max(0.f, comboTime - dt);
			attackTime = std::max(0.f, attackTime - dt);
			shieldCooldown = std::max(0.f, shieldCooldown - dt);
			shieldTime = std::max(0.f, shieldTime - dt);
			invulnerableTime = std::max(0.f, invulnerableTime - dt);
			if (pressed(sf::Keyboard::Key::F, shieldWasPressed) && shieldCooldown <= 0.f)
			{
				shieldTime = 1.1f;
				shieldCooldown = 4.2f;
				playSound(SoundEffect::Shield);
			}

			const bool attackDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
			if (attackDown && !attackWasPressed)
			{
				combo = comboTime > 0.f ? combo % 3 + 1 : 1;
				comboTime = 0.55f;
				attackTime = 0.23f;
				const float comboDamage = combo == 3 ? 2.4f : 1.2f;
				hitEnemiesInArc(112.f, comboDamage * (1.f + static_cast<float>(swordLevel) * 0.55f));
				playSound(SoundEffect::Slash);
				burst(playerPosition + sf::Vector2f(facingRight ? 55.f : -15.f, 28.f), Skins[skinIndex].trail, 5);
			}
			attackWasPressed = attackDown;

			const bool shurikenDown = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right);
			if (shurikenDown && !shurikenWasPressed && ammo > 0)
			{
				projectiles.push_back({playerPosition + sf::Vector2f(facingRight ? 50.f : -8.f, 24.f), facingRight ? 620.f : -620.f, true, true,
					1.f + static_cast<float>(shurikenLevel) * 0.75f});
				--ammo;
				playSound(SoundEffect::Shuriken);
			}
			shurikenWasPressed = shurikenDown;

			if (pressed(sf::Keyboard::Key::E, ultimateWasPressed) && ultimate >= 100.f)
			{
				ultimate = 0.f;
				invulnerableTime = 0.9f;
				ultimateFlash = 0.24f;
				playSound(SoundEffect::Ultimate);
				for (auto& enemy : enemies)
				{
					if (enemy.alive && std::abs(enemy.position.x - playerPosition.x) < 730.f)
					{
						enemy.health -= enemy.boss ? 8.f : 999.f;
						enemy.hitFlash = 0.28f;
						enemy.position.x = playerPosition.x + (enemy.position.x >= playerPosition.x ? 130.f : -130.f);
						burst(enemy.position, Skins[skinIndex].trail, 14);
					}
				}
			}

			updateEnemies(dt);
			updateProjectiles(dt);
			for (auto& enemy : enemies)
			{
				if (enemy.health <= 0.f && enemy.alive)
				{
					enemy.alive = false;
					coins += enemy.boss ? 25 : 8;
					ultimate = std::min(100.f, ultimate + (enemy.boss ? 15.f : 12.f));
					playSound(SoundEffect::Coin);
					saveProgress();
					burst(enemy.position, Skins[skinIndex].accent, 12);
				}
			}
			for (auto& particle : particles)
			{
				particle.position += particle.velocity * dt;
				particle.velocity.y += 280.f * dt;
				particle.life -= dt;
			}
			particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0.f; }), particles.end());

			cameraX = std::clamp(playerPosition.x - 390.f, 0.f, WorldWidth - static_cast<float>(ScreenWidth));
			const bool allDefeated = std::none_of(enemies.begin(), enemies.end(), [](const Enemy& enemy) { return enemy.alive; });
			if (playerPosition.x > WorldWidth - 140.f && allDefeated)
			{
				coins += tier * 5;
				playSound(SoundEffect::Coin);
				saveProgress();
				if (tier == 15) screen = Screen::Victory;
				else
				{
					unlockedTier = std::max(unlockedTier, tier + 1);
					tier = std::min(15, tier + 1);
					saveProgress();
					screen = Screen::Lobby;
				}
			}
		}

		void updateEnemies(float dt)
		{
			for (auto& enemy : enemies)
			{
				if (!enemy.alive) continue;
				enemy.hitFlash = std::max(0.f, enemy.hitFlash - dt);
				const float distance = playerPosition.x - enemy.position.x;
				if (enemy.boss && enemy.attackTimer <= 0.f && !bossAttacking)
				{
					bossAttacking = true;
					const bool phaseTwo = enemy.health <= enemy.maxHealth * 0.5f;
					bossTelegraph = phaseTwo ? 0.55f : 0.85f;
					enemy.attackTimer = std::max(0.9f, 3.1f - static_cast<float>(tier) * 0.09f) * (phaseTwo ? 0.65f : 1.f);
				}
				if (enemy.attackTimer > 0.f) enemy.attackTimer -= dt;
				if (enemy.boss && bossAttacking)
				{
					bossTelegraph -= dt;
					if (bossTelegraph <= 0.f)
					{
						bossAttacking = false;
						const float projectileSpeed = 250.f + static_cast<float>(tier) * 15.f;
						projectiles.push_back({enemy.position + sf::Vector2f(0.f, 20.f), distance >= 0.f ? projectileSpeed : -projectileSpeed, false, true});
					}
				}
				else if (std::abs(distance) > (enemy.boss ? 185.f : 52.f))
				{
					const float phaseSpeed = enemy.boss && enemy.health <= enemy.maxHealth * 0.5f ? 1.45f : 1.f;
					enemy.position.x += (distance > 0.f ? 1.f : -1.f) * enemy.speed * phaseSpeed * dt;
				}

				const float enemyWidth = enemy.boss ? 68.f : 42.f;
				const float enemyHeight = enemy.boss ? 88.f : 54.f;
				if (overlaps(makeRect(playerPosition.x + 7.f, playerPosition.y + 4.f, 34.f, 54.f),
					makeRect(enemy.position.x, enemy.position.y, enemyWidth, enemyHeight)) &&
					invulnerableTime <= 0.f && shieldTime <= 0.f)
				{
					hp = std::max(0, hp - (tier >= 10 ? 2 : 1));
					hurtTime = invulnerableTime = 1.f;
					playSound(SoundEffect::Hit);
					playerYVelocity = -280.f;
					if (hp <= 0) screen = Screen::GameOver;
				}
			}
		}

		void updateProjectiles(float dt)
		{
			for (auto& projectile : projectiles)
			{
				if (!projectile.alive) continue;
				projectile.position.x += projectile.velocity * dt;
				if (!projectile.fromPlayer && shieldTime > 0.f &&
					std::abs(projectile.position.x - playerPosition.x) < 70.f &&
					std::abs(projectile.position.y - (playerPosition.y + 28.f)) < 60.f)
				{
					projectile.fromPlayer = true;
					projectile.velocity *= -1.f;
					playSound(SoundEffect::Shield);
					continue;
				}
				if (projectile.fromPlayer)
				{
					for (auto& enemy : enemies)
					{
						if (enemy.alive && std::abs(enemy.position.x - projectile.position.x) < (enemy.boss ? 48.f : 30.f) &&
							std::abs(enemy.position.y + 25.f - projectile.position.y) < 55.f)
						{
							enemy.health -= projectile.damage;
							enemy.hitFlash = 0.2f;
							projectile.alive = false;
							ultimate = std::min(100.f, ultimate + (enemy.boss ? 8.f : 16.f));
							burst(projectile.position, Skins[skinIndex].accent, 4);
							break;
						}
					}
				}
				else if (std::abs(projectile.position.x - playerPosition.x) < 28.f &&
					std::abs(projectile.position.y - (playerPosition.y + 28.f)) < 55.f && invulnerableTime <= 0.f && shieldTime <= 0.f)
				{
					hp = std::max(0, hp - (tier >= 10 ? 2 : 1));
					projectile.alive = false;
					invulnerableTime = 1.f;
					playSound(SoundEffect::Hit);
					if (hp <= 0) screen = Screen::GameOver;
				}
				if (projectile.position.x < cameraX - 100.f || projectile.position.x > cameraX + ScreenWidth + 100.f)
					projectile.alive = false;
			}
			projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(), [](const Projectile& p) { return !p.alive; }), projectiles.end());
		}

		void hitEnemiesInArc(float range, float damage)
		{
			for (auto& enemy : enemies)
			{
				const float distance = enemy.position.x - playerPosition.x;
				if (enemy.alive && std::abs(distance) < range && (distance >= 0.f) == facingRight &&
					std::abs(enemy.position.y - playerPosition.y) < 115.f)
				{
					enemy.health -= damage;
					enemy.hitFlash = 0.22f;
					ultimate = std::min(100.f, ultimate + (enemy.boss ? 12.f : 20.f));
				}
			}
		}

		void burst(sf::Vector2f origin, sf::Color color, int amount)
		{
			for (int i = 0; i < amount; ++i)
			{
				const float angle = static_cast<float>(std::rand() % 628) / 100.f;
				const float speed = 45.f + static_cast<float>(std::rand() % 150);
				particles.push_back({origin, {std::cos(angle) * speed, std::sin(angle) * speed}, color,
					0.25f + static_cast<float>(std::rand() % 30) / 100.f});
			}
		}

		void render()
		{
			window.setView(window.getDefaultView());
			window.clear(SkyColors[static_cast<std::size_t>(tier - 1)]);
			if (screen == Screen::Title) { drawTitle(); window.display(); return; }
			if (screen == Screen::StorySelect) { drawStorySelect(); window.display(); return; }
			if (screen == Screen::StoryIntro) { drawStoryIntro(); window.display(); return; }
			if (screen == Screen::Lobby) { drawLobby(); window.display(); return; }
			if (screen == Screen::Map) { drawMap(); window.display(); return; }
			if (screen == Screen::SkinShop) { drawSkinShop(); window.display(); return; }
			if (screen == Screen::Forge) { drawForge(); window.display(); return; }
			if (screen == Screen::Settings) { drawSettings(); window.display(); return; }

			const sf::View worldView(sf::FloatRect({cameraX, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}));
			window.setView(worldView);
			drawScenery();
			drawLevel();
			if (screen != Screen::Victory) drawPlayer();
			drawCombatEffects();
			window.setView(window.getDefaultView());
			drawHud();
			if (ultimateFlash > 0.f)
			{
				const auto alpha = static_cast<std::uint8_t>(std::clamp(ultimateFlash * 720.f, 0.f, 170.f));
				drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {197, 242, 255, alpha});
			}
			if (screen == Screen::GameOver) drawOverlay("SHINOBI FALLEN", "ENTER / CLICK  -  RETRY     ESC  -  LOBBY");
			else if (screen == Screen::Victory) drawOverlay("THE SHOGUN IS DEFEATED", "ENTER / CLICK  -  LOBBY");
			window.display();
		}

		void drawTitle()
		{
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 165});
			drawText(window, font, "NINJA", 28, {135.f, 164.f}, Skins[skinIndex].accent);
			drawText(window, font, "LIRUX", 112, {125.f, 188.f}, {244, 246, 239});
			drawText(window, font, "1.0", 34, {472.f, 253.f}, Skins[skinIndex].accent);
			drawRect(window, {140.f, 331.f}, {4.f, 65.f}, Skins[skinIndex].accent);
			drawText(window, font, "A new shadow rises across the 15 dungeons.", 22, {160.f, 338.f}, {187, 204, 207});
			drawText(window, font, "START  -  CHOOSE YOUR STORY ARC", 18, {160.f, 430.f}, {255, 221, 152});
			drawText(window, font, "MOVE A/D   JUMP SPACE   SLASH M1   SHURIKEN M2   GUARD F   ULTIMATE E", 13, {140.f, 653.f}, {165, 184, 190});
			drawNinja({930.f, 330.f}, 1.f, Skins[skinIndex]);
		}

		void drawStorySelect()
		{
			static const std::array<const char*, 3> titles{{"PATH OF THE SHADOW INITIATE", "VENGEANCE OF THE CRIMSON MOON", "LEGEND OF THE CYBER RONIN"}};
			static const std::array<const char*, 3> summaries{{"A young shinobi begins the journey.", "A fallen clan's blade calls for justice.", "A forged warrior challenges the old order."}};
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 205});
			drawText(window, font, "CHOOSE YOUR STORY ARC", 36, {74.f, 75.f}, {244, 246, 239});
			for (int i = 0; i < 3; ++i)
			{
				const float y = 190.f + static_cast<float>(i) * 112.f;
				const bool selected = i == storyIndex;
				drawRect(window, {160.f, y}, {960.f, 84.f}, selected ? sf::Color(43, 76, 77) : sf::Color(24, 37, 48));
				drawRect(window, {160.f, y}, {4.f, 84.f}, selected ? Skins[skinIndex].accent : sf::Color(66, 87, 94));
				drawText(window, font, "STORY " + std::to_string(i + 1) + "  /  " + titles[static_cast<std::size_t>(i)], 19, {184.f, y + 13.f}, selected ? Skins[skinIndex].accent : sf::Color(225, 233, 228));
				drawText(window, font, summaries[static_cast<std::size_t>(i)], 15, {184.f, y + 47.f}, {164, 183, 188});
			}
			drawText(window, font, "A / D  SELECT       ENTER / CLICK  CONTINUE", 15, {375.f, 630.f}, {255, 221, 152});
		}

		void drawStoryIntro()
		{
			static const std::array<const char*, 3> titles{{"THE FIRST SHADOW", "BLOOD MOON RISING", "A RONIN REBORN"}};
			static const std::array<const char*, 3> prose{{"At the edge of the bamboo forest, a new shinobi takes up the blade.", "The Crimson Moon has returned. Your clan's story is not yet over.", "Steel and circuit meet beneath the sky temple. The old code awakens."}};
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 210});
			drawText(window, font, "STORY " + std::to_string(storyIndex + 1), 16, {160.f, 212.f}, Skins[skinIndex].accent);
			drawText(window, font, titles[static_cast<std::size_t>(storyIndex)], 34, {160.f, 252.f}, {244, 246, 239});
			drawText(window, font, prose[static_cast<std::size_t>(storyIndex)], 19, {160.f, 318.f}, {187, 204, 207});
			drawText(window, font, "The journey begins in the Main Lobby.", 16, {160.f, 367.f}, {167, 188, 192});
			drawText(window, font, "ENTER / CLICK  -  CONTINUE", 16, {160.f, 470.f}, {255, 221, 152});
		}

		void drawLobby()
		{
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 205});
			drawText(window, font, "MAIN LOBBY", 38, {78.f, 64.f}, {244, 246, 239});
			drawText(window, font, "STORY " + std::to_string(storyIndex + 1) + "     COINS  " + std::to_string(coins), 15, {82.f, 119.f}, {255, 221, 152});
			static const std::array<const char*, 3> labels{{"DUNGEON MAP", "SKIN SHOP", "WEAPON FORGE"}};
			static const std::array<const char*, 3> details{{"Enter the next unlocked tier", "Buy and equip shinobi outfits", "Upgrade sword and shuriken damage"}};
			for (int i = 0; i < 3; ++i)
			{
				const float x = 100.f + static_cast<float>(i) * 365.f;
				const bool selected = i == lobbyChoice;
				drawRect(window, {x, 242.f}, {320.f, 210.f}, selected ? sf::Color(43, 76, 77) : sf::Color(24, 37, 48));
				drawRect(window, {x, 242.f}, {320.f, 4.f}, selected ? Skins[skinIndex].accent : sf::Color(66, 87, 94));
				drawText(window, font, labels[static_cast<std::size_t>(i)], 21, {x + 24.f, 284.f}, selected ? Skins[skinIndex].accent : sf::Color(231, 238, 233));
				drawText(window, font, details[static_cast<std::size_t>(i)], 14, {x + 24.f, 337.f}, {164, 183, 188});
			}
			drawText(window, font, "A / D  SELECT       ENTER / CLICK  OPEN       P  SETTINGS", 15, {300.f, 550.f}, {255, 221, 152});
			drawText(window, font, "OUTFIT  " + std::string(Skins[skinIndex].name) + "     SWORD " + std::to_string(swordLevel) + "     SHURIKEN " + std::to_string(shurikenLevel), 14, {240.f, 605.f}, {173, 192, 194});
			if (saveWarning) drawText(window, font, "SAVE FAILED - CHECK FOLDER PERMISSIONS", 12, {430.f, 663.f}, {255, 133, 119});
		}

		void drawSkinShop()
		{
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 205});
			drawText(window, font, "SKIN SHOP", 36, {74.f, 62.f}, {244, 246, 239});
			drawText(window, font, "NINJA COINS  " + std::to_string(coins), 15, {76.f, 112.f}, {255, 221, 152});
			drawNinja({560.f, 210.f}, 1.6f, Skins[static_cast<std::size_t>(shopSkinIndex)]);
			drawText(window, font, Skins[static_cast<std::size_t>(shopSkinIndex)].name, 24, {390.f, 397.f}, Skins[static_cast<std::size_t>(shopSkinIndex)].accent);
			const bool owned = ownedSkins[static_cast<std::size_t>(shopSkinIndex)];
			const int cost = 100 + shopSkinIndex * 75;
			const std::string action = owned ? (skinIndex == shopSkinIndex ? "EQUIPPED" : "ENTER  -  EQUIP") : "ENTER  -  BUY FOR " + std::to_string(cost) + " COINS";
			drawText(window, font, owned ? action : action + (coins < cost ? "  (NEED MORE COINS)" : ""), 17, {365.f, 455.f}, owned ? Skins[static_cast<std::size_t>(shopSkinIndex)].accent : sf::Color(255, 221, 152));
			for (int i = 0; i < static_cast<int>(Skins.size()); ++i)
			{
				const float x = 270.f + static_cast<float>(i) * 145.f;
				drawRect(window, {x, 545.f}, {110.f, 42.f}, i == shopSkinIndex ? sf::Color(49, 80, 79) : sf::Color(26, 39, 49));
				drawText(window, font, ownedSkins[static_cast<std::size_t>(i)] ? "OWNED" : std::to_string(100 + i * 75), 12, {x + 24.f, 558.f}, Skins[static_cast<std::size_t>(i)].accent);
			}
			drawText(window, font, "A / D  BROWSE       ENTER  BUY / EQUIP       ESC  LOBBY", 14, {300.f, 638.f}, {255, 221, 152});
		}

		void drawForge()
		{
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 205});
			drawText(window, font, "WEAPON UPGRADE FORGE", 36, {74.f, 62.f}, {244, 246, 239});
			drawText(window, font, "NINJA COINS  " + std::to_string(coins), 15, {76.f, 112.f}, {255, 221, 152});
			for (int i = 0; i < 2; ++i)
			{
				const int level = i == 0 ? swordLevel : shurikenLevel;
				const int cost = 100 + level * 100;
				const float y = 220.f + static_cast<float>(i) * 140.f;
				const bool selected = i == forgeChoice;
				drawRect(window, {180.f, y}, {920.f, 104.f}, selected ? sf::Color(43, 76, 77) : sf::Color(24, 37, 48));
				drawText(window, font, i == 0 ? "SWORD / M1 DAMAGE" : "SHURIKEN / M2 DAMAGE", 20, {210.f, y + 15.f}, selected ? Skins[skinIndex].accent : sf::Color(231, 238, 233));
				drawText(window, font, "LEVEL " + std::to_string(level) + " / 5", 15, {210.f, y + 55.f}, {173, 192, 194});
				drawText(window, font, level >= 5 ? "MAX LEVEL" : "UPGRADE  " + std::to_string(cost) + " COINS", 15, {785.f, y + 39.f}, level >= 5 ? sf::Color(156, 211, 170) : sf::Color(255, 221, 152));
			}
			drawText(window, font, "A / D  SELECT       ENTER  UPGRADE       ESC  LOBBY", 14, {340.f, 565.f}, {255, 221, 152});
		}

		void drawSettings()
		{
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 230});
			drawText(window, font, "SETTINGS", 36, {490.f, 108.f}, {244, 246, 239});
			const std::array<std::string, 4> rows{{"RESUME", "SFX  " + std::string(sfxEnabled ? "ON" : "OFF"), "MUSIC  " + std::string(musicEnabled ? "ON" : "OFF"), "BACK TO LOBBY"}};
			for (int i = 0; i < static_cast<int>(rows.size()); ++i)
			{
				const float y = 205.f + static_cast<float>(i) * 70.f;
				const bool selected = settingsChoice == i;
				drawRect(window, {390.f, y}, {500.f, 52.f}, selected ? sf::Color(43, 76, 77) : sf::Color(24, 37, 48));
				drawText(window, font, rows[static_cast<std::size_t>(i)], 18, {425.f, y + 12.f}, selected ? Skins[skinIndex].accent : sf::Color(231, 238, 233));
			}
			drawText(window, font, "A / D MOVE   SPACE / W JUMP   M1 SWORD   M2 SHURIKEN   F SHIELD   E ULTIMATE", 13, {205.f, 525.f}, {173, 192, 194});
			drawText(window, font, "W / S SELECT       ENTER / CLICK CONFIRM       ESC RESUME", 14, {350.f, 592.f}, {255, 221, 152});
		}

		void drawSkins()
		{
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 195});
			drawText(window, font, "SKIN LOCKER", 36, {70.f, 66.f}, {244, 246, 239});
			drawText(window, font, "Choose your shinobi colorway", 17, {74.f, 112.f}, {159, 180, 187});
			drawNinja({525.f, 213.f}, 1.7f, Skins[skinIndex]);
			drawText(window, font, Skins[skinIndex].name, 24, {415.f, 460.f}, Skins[skinIndex].accent);
			drawText(window, font, "SLASH TRAIL  /  SCARF  /  CHAKRA", 13, {427.f, 498.f}, {166, 183, 189});
			for (int i = 0; i < static_cast<int>(Skins.size()); ++i)
			{
				const float x = 262.f + static_cast<float>(i) * 142.f;
				sf::CircleShape swatch(26.f);
				swatch.setPosition({x, 560.f});
				swatch.setFillColor(Skins[static_cast<std::size_t>(i)].suit);
				swatch.setOutlineThickness(i == skinIndex ? 3.f : 1.f);
				swatch.setOutlineColor(i == skinIndex ? Skins[static_cast<std::size_t>(i)].accent : sf::Color(100, 116, 128));
				window.draw(swatch);
			}
			drawText(window, font, "A / D  SELECT       ENTER / CLICK  CONTINUE", 16, {369.f, 644.f}, {255, 221, 152});
		}

		void drawMap()
		{
			drawScenery();
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {8, 14, 24, 205});
			drawText(window, font, "DUNGEON MAP", 36, {68.f, 52.f}, {244, 246, 239});
			drawText(window, font, "SELECT TIER  /  DEFEAT EACH GATEKEEPER TO UNLOCK THE NEXT", 14, {72.f, 101.f}, {164, 184, 190});
			for (int i = 0; i < 15; ++i)
			{
				const float x = 102.f + static_cast<float>(i % 5) * 226.f;
				const float y = 172.f + static_cast<float>(i / 5) * 130.f;
				const bool unlocked = i + 1 <= unlockedTier;
				const bool selected = i + 1 == tier;
				drawRect(window, {x, y}, {196.f, 94.f}, selected ? sf::Color(49, 88, 85) : sf::Color(25, 38, 49));
				drawRect(window, {x, y}, {3.f, 94.f}, selected ? Skins[skinIndex].accent : sf::Color(69, 92, 102));
				drawText(window, font, unlocked ? "TIER " + std::to_string(i + 1) : "LOCKED", 12, {x + 14.f, y + 13.f}, unlocked ? Skins[skinIndex].accent : sf::Color(106, 120, 126));
				drawText(window, font, unlocked ? DungeonNames[static_cast<std::size_t>(i)] : "???", 14, {x + 14.f, y + 41.f}, unlocked ? sf::Color(230, 238, 231) : sf::Color(106, 120, 126));
				if ((i + 1) % 5 == 0 && unlocked) drawText(window, font, "BOSS", 10, {x + 145.f, y + 14.f}, {255, 151, 129});
			}
			drawText(window, font, "A / D  TIER       W / S  JUMP 5       ENTER / CLICK  ENTER DUNGEON       ESC  LOBBY", 13, {155.f, 610.f}, {255, 221, 152});
			drawText(window, font, "COINS  " + std::to_string(coins) + "       OUTFIT  " + Skins[skinIndex].name, 13, {72.f, 663.f}, {167, 188, 192});
		}

		void drawScenery()
		{
			const std::size_t theme = static_cast<std::size_t>(tier - 1);
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, SkyColors[theme]);
			sf::CircleShape moon(48.f);
			moon.setPosition({950.f, 85.f});
			moon.setFillColor({235, 218, 179, 185});
			window.draw(moon);
			for (int layer = 0; layer < 3; ++layer)
			{
				const float parallax = layer == 0 ? 0.10f : layer == 1 ? 0.27f : 0.48f;
				const float baseY = 400.f + static_cast<float>(layer) * 72.f;
				const sf::Color shade = layer == 0 ? sf::Color(27, 53, 61) : layer == 1 ? sf::Color(22, 43, 49) : sf::Color(17, 34, 39);
				for (int i = -1; i < 9; ++i)
				{
					const float x = static_cast<float>(i) * 210.f - std::fmod(cameraX * parallax, 210.f);
					if (tier == 6 || tier == 13)
					{
						drawRect(window, {x, baseY - 165.f}, {135.f, 185.f}, shade);
						drawRect(window, {x + 28.f, baseY - 122.f}, {8.f, 44.f}, {126, 112, 74, 130});
					}
					else if (tier == 4 || tier == 5 || tier == 10 || tier == 15)
					{
						drawRect(window, {x + 35.f, baseY - 110.f}, {115.f, 110.f}, shade);
						drawRect(window, {x + 20.f, baseY - 121.f}, {145.f, 13.f}, {14, 27, 34});
						drawRect(window, {x + 60.f, baseY - 155.f}, {62.f, 45.f}, shade);
					}
					else
					{
						drawRect(window, {x + 87.f, baseY - 245.f}, {17.f, 245.f}, shade);
						sf::CircleShape crown(92.f);
						crown.setScale({1.f, 0.76f});
						crown.setPosition({x + 47.f, baseY - 300.f});
						crown.setFillColor(shade);
						window.draw(crown);
					}
					if (tier == 3 || tier == 7 || tier == 12)
					{
						sf::CircleShape leaf(5.f + static_cast<float>((i + 8) % 3) * 2.f);
						leaf.setPosition({x + 130.f, 200.f + static_cast<float>((i * 37 + 650) % 220)});
						leaf.setFillColor(tier == 3 ? sf::Color(247, 147, 175, 185) : tier == 7 ? sf::Color(229, 139, 75, 190) : sf::Color(250, 102, 52, 180));
						window.draw(leaf);
					}
				}
			}
			drawRect(window, {0.f, 650.f}, {1280.f, 70.f}, {13, 23, 31});
		}

		void drawLevel()
		{
			for (const auto& platform : platforms)
			{
				drawRect(window, platform.position, platform.size, {37, 49, 54});
				drawRect(window, platform.position, {platform.size.x, 5.f}, {112, 160, 143});
			}
			const float gateX = WorldWidth - 130.f;
			drawRect(window, {gateX, GroundY - 100.f}, {58.f, 100.f}, {20, 33, 40});
			drawRect(window, {gateX + 8.f, GroundY - 91.f}, {42.f, 91.f}, Skins[skinIndex].accent);
			drawRect(window, {gateX + 15.f, GroundY - 80.f}, {28.f, 80.f}, {19, 30, 37});

			for (const auto& enemy : enemies)
			{
				if (!enemy.alive) continue;
				const bool phaseTwo = enemy.boss && enemy.health <= enemy.maxHealth * 0.5f;
				const sf::Color body = enemy.hitFlash > 0.f ? sf::Color(255, 255, 255) : enemy.boss ? (phaseTwo ? sf::Color(154, 42, 57) : sf::Color(96, 38, 48)) : sf::Color(55, 49, 59);
				drawRect(window, {enemy.position.x + 7.f, enemy.position.y + 18.f}, {enemy.boss ? 54.f : 30.f, enemy.boss ? 58.f : 32.f}, body);
				drawRect(window, enemy.position, {enemy.boss ? 68.f : 42.f, 22.f}, body);
				drawRect(window, {enemy.position.x + (enemy.boss ? 15.f : 10.f), enemy.position.y + 9.f}, {enemy.boss ? 39.f : 22.f, 5.f}, {250, 113, 92});
				if (enemy.boss)
				{
					drawRect(window, {enemy.position.x + 11.f, enemy.position.y - 12.f}, {46.f, 5.f}, {53, 35, 42});
					drawRect(window, {enemy.position.x + 11.f, enemy.position.y - 12.f}, {46.f * std::max(0.f, enemy.health / enemy.maxHealth), 5.f}, {239, 72, 81});
					if (bossAttacking) drawText(window, font, "!", 26, {enemy.position.x + 28.f, enemy.position.y - 48.f}, {255, 213, 112});
				}
			}
		}

		void drawNinja(sf::Vector2f position, float scale, const Skin& skin)
		{
			drawRect(window, {position.x + 7.f * scale, position.y + 22.f * scale}, {28.f * scale, 37.f * scale}, skin.suit);
			sf::CircleShape head(17.f * scale);
			head.setPosition({position.x + 6.f * scale, position.y});
			head.setFillColor(skin.suit);
			window.draw(head);
			drawRect(window, {position.x + 7.f * scale, position.y + 15.f * scale}, {29.f * scale, 7.f * scale}, skin.accent);
			drawRect(window, {position.x + 12.f * scale, position.y + 16.f * scale}, {5.f * scale, 3.f * scale}, {245, 246, 235});
			drawRect(window, {position.x + 26.f * scale, position.y + 16.f * scale}, {5.f * scale, 3.f * scale}, {245, 246, 235});
			drawRect(window, {position.x + 9.f * scale, position.y + 55.f * scale}, {9.f * scale, 15.f * scale}, skin.suit);
			drawRect(window, {position.x + 25.f * scale, position.y + 55.f * scale}, {9.f * scale, 15.f * scale}, skin.suit);
			sf::ConvexShape scarf(3);
			scarf.setPoint(0, {0.f, 0.f});
			scarf.setPoint(1, {-75.f * scale, 13.f * scale});
			scarf.setPoint(2, {-8.f * scale, 22.f * scale});
			scarf.setPosition({position.x + 12.f * scale, position.y + 27.f * scale});
			scarf.setFillColor(skin.accent);
			window.draw(scarf);
		}

		void drawPlayer()
		{
			if (hurtTime > 0.f && static_cast<int>(hurtTime * 16.f) % 2 == 0) return;
			drawNinja(playerPosition, 1.f, Skins[skinIndex]);
			if (shieldTime > 0.f)
			{
				sf::CircleShape barrier(47.f);
				barrier.setPosition({playerPosition.x - 4.f, playerPosition.y + 8.f});
				barrier.setFillColor({79, 210, 221, 35});
				barrier.setOutlineThickness(3.f);
				barrier.setOutlineColor({110, 231, 236, 190});
				window.draw(barrier);
			}
			if (attackTime > 0.f)
			{
				sf::RectangleShape slash({72.f, 5.f});
				slash.setPosition({playerPosition.x + (facingRight ? 35.f : -63.f), playerPosition.y + 29.f});
				slash.setRotation(sf::degrees(facingRight ? -30.f : 30.f));
				slash.setFillColor(Skins[skinIndex].trail);
				window.draw(slash);
			}
		}

		void drawCombatEffects()
		{
			for (const auto& projectile : projectiles)
			{
				sf::CircleShape star(8.f, 4);
				star.setPosition({projectile.position.x - 8.f, projectile.position.y - 8.f});
				star.setRotation(sf::degrees(45.f));
				star.setFillColor(projectile.fromPlayer ? Skins[skinIndex].accent : sf::Color(255, 111, 91));
				window.draw(star);
			}
			for (const auto& particle : particles)
			{
				sf::CircleShape dot(3.f);
				dot.setPosition(particle.position);
				dot.setFillColor(particle.color);
				window.draw(dot);
			}
		}

		void drawHud()
		{
			drawRect(window, {0.f, 0.f}, {1280.f, 77.f}, {8, 15, 23, 220});
			drawText(window, font, "TIER " + std::to_string(tier) + "  /  " + DungeonNames[static_cast<std::size_t>(tier - 1)], 17, {28.f, 15.f}, Skins[skinIndex].accent);
			drawText(window, font, "HP", 12, {29.f, 46.f}, {172, 190, 191});
			for (int i = 0; i < 5; ++i)
			{
				sf::CircleShape heart(6.f);
				heart.setPosition({62.f + static_cast<float>(i) * 19.f, 47.f});
				heart.setFillColor(i < hp ? sf::Color(248, 99, 104) : sf::Color(68, 72, 79));
				window.draw(heart);
			}
			drawText(window, font, "SHURIKEN  " + std::to_string(ammo), 13, {193.f, 47.f}, {218, 227, 224});
			const std::string guard = shieldCooldown <= 0.f ? "READY" : std::to_string(static_cast<int>(shieldCooldown)) + "s";
			drawText(window, font, "GUARD F  " + guard, 13, {333.f, 47.f}, shieldCooldown <= 0.f ? Skins[skinIndex].accent : sf::Color(164, 177, 179));
			drawText(window, font, "SWORD " + std::to_string(swordLevel) + "  /  SHURIKEN " + std::to_string(shurikenLevel), 12, {785.f, 48.f}, {203, 218, 214});
			drawText(window, font, "[P] SETTINGS", 12, {1097.f, 52.f}, {178, 195, 195});
			drawText(window, font, "PHANTOM E", 12, {514.f, 22.f}, {209, 219, 217});
			drawRect(window, {514.f, 48.f}, {160.f, 9.f}, {46, 58, 64});
			drawRect(window, {514.f, 48.f}, {160.f * ultimate / 100.f, 9.f}, Skins[skinIndex].accent);
			drawText(window, font, std::to_string(static_cast<int>(ultimate)) + "%", 11, {681.f, 45.f}, {205, 218, 214});
			drawText(window, font, "COINS  " + std::to_string(coins), 15, {1120.f, 26.f}, {255, 218, 123});
			if (tier % 5 == 0)
			{
				float bossHealth = 0.f;
				float bossMaxHealth = 0.f;
				bool bossAlive = false;
				for (const auto& enemy : enemies)
				{
					if (!enemy.boss) continue;
					bossMaxHealth += enemy.maxHealth;
					bossHealth += std::max(0.f, enemy.health);
					bossAlive = bossAlive || enemy.alive;
				}
				if (bossAlive && bossMaxHealth > 0.f)
				{
					const std::string name = tier == 5 ? "IRON ONI CRUSHER" : tier == 10 ? "PHANTOM KUNOICHI TWINS" : "DEMON SHOGUN KURO";
					drawText(window, font, name, 13, {525.f, 91.f}, {255, 203, 174});
					drawRect(window, {420.f, 114.f}, {440.f, 9.f}, {54, 37, 43});
					drawRect(window, {420.f, 114.f}, {440.f * std::clamp(bossHealth / bossMaxHealth, 0.f, 1.f), 9.f}, {224, 68, 78});
				}
			}
			if (playerPosition.x < WorldWidth - 500.f)
				drawText(window, font, "DEFEAT ALL GUARDIANS  /  REACH THE GATE", 12, {490.f, 681.f}, {176, 193, 191});
		}

		void drawOverlay(const std::string& title, const std::string& subtitle)
		{
			drawRect(window, {0.f, 0.f}, {1280.f, 720.f}, {7, 13, 21, 208});
			drawText(window, font, title, 38, {395.f, 280.f}, {244, 246, 239});
			drawText(window, font, subtitle, 15, {345.f, 350.f}, Skins[skinIndex].accent);
		}
	};

	inline int run()
	{
		sf::RenderWindow window(sf::VideoMode({ScreenWidth, ScreenHeight}), "Ninja Lirux 1.0", sf::Style::Titlebar | sf::Style::Close);
		window.setFramerateLimit(60);
		window.setKeyRepeatEnabled(false);
		sf::Font font;
		const std::array<const char*, 3> paths{{
			"C:\\Windows\\Fonts\\segoeui.ttf",
			"C:\\Windows\\Fonts\\arial.ttf",
			"C:\\Windows\\Fonts\\calibri.ttf"
		}};
		bool loaded = false;
		for (const char* path : paths)
		{
			if (font.openFromFile(path)) { loaded = true; break; }
		}
		if (!loaded) return 1;
		Game game(window, font);
		game.run();
		return 0;
	}
}

inline int runNinjaLirux()
{
	return ninja_lirux::run();
}
