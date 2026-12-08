#pragma once

#include "AssetManager.h"
#include "AudioSystem.h"
#include "GameTypes.h"
#include "LevelBuilder.h"
#include <SFML/Graphics.hpp>
#include <array>
#include <random>
#include <string>
#include <vector>

namespace ninja_lirux
{
	class Game
	{
	public:
		Game(sf::RenderWindow& renderWindow, const sf::Font& gameFont);
		~Game();

		void run();

	private:
		void pollEvents();
		void updateInputSnapshot();
		bool keyDown(sf::Keyboard::Key key) const;
		bool keyJustPressed(sf::Keyboard::Key key) const;
		bool isHovering(sf::FloatRect rect) const;

		void update(float dt);
		void updateLoading(float dt);
		void updateMenuScreens(float dt);
		void updateGameplay(float dt);
		void updatePlatforms(float dt);
		void updateWeather(float dt);
		void updateEnemies(float dt);
		void updateBatEnemy(Enemy& enemy, float dt);
		void updateProjectiles(float dt);
		void updateHazards(float dt);
		void updatePrincessRescue(float dt);
		void updateCollectibles(float dt);
		void updateParticlesAndEffects(float dt);

		void startLevel(int level);
		void startEndlessMode();
		void beginTitle();
		void returnToLobby();
		void applyDamage(int amount, float knockbackDir = 0.f);
		void handleDeath();
		void triggerParry(sf::Vector2f location, Enemy* attacker);
		void hitEnemiesInArc(float range, float damage, bool finisher, float chillDur = 0.f, bool shockwave = false);
		float playerDamageMult() const;
		void firePlayerArrow(const WeaponDef& bow, float angleOffsetDeg, float damageScale, bool isCrit);
		void spawnBurst(sf::Vector2f origin, sf::Color color, int amount, float speedScale = 1.f, bool additive = false);
		void spawnFloatingText(sf::Vector2f pos, const std::string& label, sf::Color color, unsigned size = 15);
		void addShake(float amount);

		float activeWorldWidth() const;
		sf::FloatRect playerHitbox() const;
		int healthCapacity() const;
		void saveProgress();
		void loadProgress();
		void applyDisplayMode();
		void refreshUiView();

		// Rendering (implemented in GameRender.cpp)
		void render();
		void drawScenery() const;
		void drawWeather() const;
		void drawLevel() const;
		void drawPlayer() const;
		void drawCombatEffects() const;
		void drawHud(sf::RenderTarget& target) const;
		void drawSettingsButton(sf::RenderTarget& target) const;
		void drawLoading(sf::RenderTarget& target) const;
		void drawTitle() const;
		void drawStorySelect() const;
		void drawStoryIntro() const;
		void drawModeSelect() const;
		void drawLobby() const;
		void drawCharacterSelect() const;
		void drawMap() const;
		void drawWeaponShop() const;
		void drawInventory() const;
		void drawSkinShop() const;
		void drawForge() const;
		void drawSettings() const;
		void drawControls() const;
		void drawLevelComplete() const;
		void drawGameOver() const;
		void drawPrincessCage() const;
		void drawEnding() const;

		sf::RenderWindow& window;
		const sf::Font& font;
		// Fixed 1280x720 play area, letterboxed into whatever screen we get.
		sf::View uiView{sf::FloatRect({0.f, 0.f},
			{static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)})};
		bool fullscreen = false;
		AssetManager assets;
		AudioSystem audio;
		sf::Clock clock;
		sf::Clock animClock;
		std::mt19937 rng{std::random_device{}()};

		// Input snapshot
		std::array<bool, sf::Keyboard::KeyCount> currKeys{};
		std::array<bool, sf::Keyboard::KeyCount> prevKeys{};
		bool prevMouseLeft = false;
		bool prevMouseRight = false;
		bool mouseLeftClicked = false;
		bool mouseRightClicked = false;
		sf::Vector2f mousePos{};

		// Screen & persistent progression
		Screen screen = Screen::Loading;
		Screen settingsReturn = Screen::Lobby;
		GameMode gameMode = GameMode::Normal;
		AvatarClass avatarClass = AvatarClass::Shinobi;
		int skinIndex = 0;
		int equippedKatana = 0;
		int equippedBow = 0;
		int storyIndex = 0;
		int modeChoice = 0;
		int lobbyChoice = 0;
		int charChoice = 0;
		int shopTab = 0; // 0 = Katanas, 1 = Bows
		int shopWeaponIndex = 0;
		int invTab = 0;  // 0 = Katanas, 1 = Bows, 2 = Skins
		int shopSkinIndex = 1;
		int forgeChoice = 0;
		int settingsChoice = 0;
		int completionChoice = 0;
		int rescuePhase = 0;
		float rescueTimer = 0.f;
		float endingTimer = 0.f;
		int swordLevel = 0;
		int shurikenLevel = 0;
		// Princess magic tracks. She never buys weapons, so her forge feeds these.
		int royalFocusLevel = 0;
		int moonBloomLevel = 0;
		bool princessUnlocked = false;
		std::array<bool, 5> ownedSkins{{true, false, false, false, false}};
		std::array<bool, 5> ownedKatanas{{true, false, false, false, false}};
		std::array<bool, 5> ownedBows{{true, false, false, false, false}};
		int tier = 1;
		int unlockedTier = 1;
		int coins = 0;
		int highestWave = 0;
		int totalKills = 0;
		bool saveWarning = false;

		// Gameplay & Endless Wave state
		int hp = 5;
		int ammo = 5;
		int comboStep = 0;
		int styleCombo = 0;
		int runKills = 0;
		int marksmanShotCount = 0;
		int currentWave = 1;
		bool newWaveRecord = false;
		float waveCooldownTimer = 0.f;
		float styleComboTimer = 0.f;
		float ammoRegenTimer = 0.f;
		float ultimate = 0.f;
		float bloomBuffTimer = 0.f;   // Moon Bloom damage buff remaining (x2 while active)
		float bloomAnimTimer = 0.f;   // Moon Bloom petal burst animation
		float shieldCooldown = 0.f;
		float shieldTime = 0.f;
		float parryWindowTimer = 0.f;
		float attackTime = 0.f;
		float attackDuration = 0.21f;
		float throwTime = 0.f;
		float dashTime = 0.f;
		float dashCooldown = 0.f;
		float dashAfterimageTimer = 0.f;
		float hurtTime = 0.f;
		float comboResetTime = 0.f;
		float invulnerableTime = 0.f;
		float ultimateFlash = 0.f;
		float hitstopTimer = 0.f;
		float shakeTrauma = 0.f;
		float levelTime = 0.f;
		float deathAnimTimer = 0.f;

		// Platforming physics
		sf::Vector2f playerPosition{90.f, GroundY - 62.f};
		sf::Vector2f playerVelocity{0.f, 0.f};
		float coyoteTimer = 0.f;
		float jumpBufferTimer = 0.f;
		float dropThroughTimer = 0.f;
		float cameraX = 0.f;
		float checkpointX = 90.f;
		float dashDir = 1.f;
		bool facingRight = true;
		bool playerMoving = false;
		bool grounded = false;
		bool crouching = false;
		bool doubleJumpAvailable = true;
		bool airDashAvailable = true;
		bool bossIntroPlayed = false;

		// World objects
		std::vector<Platform> platforms;
		std::vector<sf::FloatRect> groundGaps;
		std::vector<CollectibleCoin> levelCoins;
		std::vector<Pickup> pickups;
		std::vector<Checkpoint> checkpoints;
		std::vector<Hazard> hazards;
		std::vector<Prop> props;
		std::vector<Enemy> enemies;
		std::vector<Projectile> projectiles;
		std::vector<Particle> particles;
		std::vector<Afterimage> afterimages;
		std::vector<FloatingText> floatingTexts;
		std::vector<WeatherParticle> weatherParticles;

		// Loading screen state
		struct LoadingPetal
		{
			sf::Vector2f position{};
			sf::Vector2f velocity{};
			float size = 4.f;
			float rotation = 0.f;
			float spin = 0.f;
			float phase = 0.f;
			sf::Color color{};
		};
		std::vector<LoadingPetal> loadingPetals;
		float loadingShown = 0.f;
		float loadingElapsed = 0.f;
		float loadingFinishTimer = 0.f;
		float loadingTipTimer = 0.f;
		int loadingTipIndex = 0;
		bool loadingReady = false;
		bool audioReady = false;
	};

	inline int run()
	{
		sf::RenderWindow window(sf::VideoMode({ScreenWidth, ScreenHeight}), "Ninja Lirux 2.0", sf::Style::Titlebar | sf::Style::Close);
		window.setFramerateLimit(60);
		window.setKeyRepeatEnabled(false);

		sf::Font font;
		const std::array<const char*, 3> fontPaths{{
			"C:\\Windows\\Fonts\\segoeui.ttf",
			"C:\\Windows\\Fonts\\arial.ttf",
			"C:\\Windows\\Fonts\\calibri.ttf"
		}};
		bool fontLoaded = false;
		for (const char* path : fontPaths)
		{
			if (font.openFromFile(path))
			{
				fontLoaded = true;
				break;
			}
		}
		if (!fontLoaded) return 1;

		Game game(window, font);
		game.run();
		return 0;
	}
}
