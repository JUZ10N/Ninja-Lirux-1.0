#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ninja_lirux
{
	constexpr unsigned ScreenWidth = 1280;
	constexpr unsigned ScreenHeight = 720;
	constexpr float GroundY = 620.f;
	constexpr float WorldWidth = 3200.f;
	constexpr float EndlessWorldWidth = 1800.f;
	// The moon princess hangs caged at the far end of the final citadel.
	inline constexpr float PrincessCageX = WorldWidth - 340.f;
	constexpr float Pi = 3.14159265f;

	enum class AvatarClass { Shinobi, Marksman, Princess };

	struct Skin
	{
		const char* name;
		const char* subtitle;
		sf::Color suit;
		sf::Color accent;
		sf::Color trail;
	};

	inline const std::array<Skin, 5> Skins{{
		{"MIDNIGHT SHADOW", "Balanced Ghost of the Bamboo Vale", {24, 31, 48}, {76, 222, 221}, {98, 242, 231}},
		{"BLOOD-MOON", "Crimson Fang of the Fallen Clan", {65, 24, 37}, {246, 78, 91}, {255, 113, 120}},
		{"JADE WIND", "Swift Zephyr of the Emerald Peaks", {24, 57, 48}, {112, 227, 155}, {150, 255, 180}},
		{"CYBER-LIRUX", "Neon Ronin Forged in Circuitry", {54, 43, 28}, {255, 207, 87}, {255, 224, 120}},
		{"FROST SPIRIT", "Glacial Phantom of the Northern Pass", {39, 51, 72}, {147, 205, 255}, {192, 230, 255}}
	}};

	struct WeaponDef
	{
		const char* name;
		const char* perk;
		int cost;
		float damageMult;
		float speedMult;     // swing speed or bow fire-rate multiplier
		float reachOrSpeed;  // melee range (px) or arrow velocity (px/s)
		int pierceCount;     // bows: how many enemies an arrow pierces
		float chillDuration; // slows enemy movement
		bool multiShot;      // bows: fires twin angled energy arrows; katanas: wider shockwave
		bool bonusHealOnKill;
		sf::Color bladeColor;
		sf::Color glowColor;
	};

	inline const std::array<WeaponDef, 5> Katanas{{
		{"IRON WAKIZASHI", "Standard shinobi steel. Reliable & balanced.", 0, 1.00f, 1.00f, 114.f, 0, 0.f, false, false, {196, 210, 218}, {135, 220, 225}},
		{"CRIMSON MURAMASA", "Wider slash arc (+18%) with blood-moon edge.", 180, 1.35f, 1.05f, 134.f, 0, 0.f, false, false, {244, 86, 102}, {255, 118, 124}},
		{"JADE WIND BLADE", "Rapid combo swings (+20% speed) & gale edge.", 320, 1.65f, 1.22f, 128.f, 0, 0.f, false, false, {112, 236, 165}, {156, 255, 194}},
		{"THUNDER RAIKIRI", "High-voltage strikes stun & cleave wide arcs.", 500, 2.00f, 1.15f, 146.f, 0, 0.7f, true, false, {255, 216, 98}, {255, 240, 152}},
		{"VOID DRAGON KATANA", "Mythic blade. Grants +1 HP every 6 kills.", 750, 2.45f, 1.25f, 156.f, 0, 0.4f, true, true, {195, 132, 255}, {235, 180, 255}}
	}};

	inline const std::array<WeaponDef, 5> Bows{{
		{"BAMBOO SHORTBOW", "Light shinobi recurve. Quick & accurate draw.", 0, 1.00f, 1.00f, 780.f, 1, 0.f, false, false, {178, 146, 96}, {120, 228, 220}},
		{"VIPER LONGBOW", "High-velocity venomous arrows (+25% speed).", 180, 1.35f, 1.08f, 980.f, 1, 0.f, false, false, {104, 216, 130}, {162, 255, 152}},
		{"FROSTSPIRIT RECURVE", "Crystalline arrows chill & slow targets.", 320, 1.65f, 1.15f, 920.f, 2, 1.6f, false, false, {146, 212, 255}, {204, 242, 255}},
		{"SOLAR PHOENIX BOW", "Twin-arrow spread volley with blazing tips.", 500, 1.85f, 1.20f, 960.f, 2, 0.f, true, false, {255, 138, 76}, {255, 214, 118}},
		{"ECLIPSE SHADOWBOW", "Pierces 4 foes & steals 1 HP every 6 kills.", 750, 2.35f, 1.28f, 1100.f, 4, 0.5f, true, true, {218, 128, 255}, {244, 186, 255}}
	}};

	// Forge upgrades: ten levels per weapon track. Every level costs noticeably
	// more than the one before, so mastering a blade takes real grinding.
	inline constexpr int MaxUpgradeLevel = 10;

	inline int upgradeCost(int level)
	{
		const int clamped = std::clamp(level, 0, MaxUpgradeLevel - 1);
		return 80 + clamped * 26 + clamped * clamped * 9;
	}

	enum class WeatherType
	{
		Fireflies,
		Rain,
		Sakura,
		Embers,
		Snow,
		AutumnLeaves,
		Ash,
		VoidSparks
	};

	enum class SceneryStyle
	{
		Bamboo,
		Waterfall,
		Temple,
		Cavern,
		Citadel
	};

	struct DungeonTheme
	{
		const char* name;
		sf::Color skyTop;
		sf::Color skyBottom;
		sf::Color moonColor;
		sf::Color farShade;
		sf::Color midShade;
		sf::Color nearShade;
		sf::Color groundFill;
		sf::Color groundTrim;
		WeatherType weather;
		SceneryStyle style;
	};

	inline const std::array<DungeonTheme, 15> Themes{{
		{"BAMBOO FOREST",   {15, 34, 42}, {31, 66, 70}, {235, 228, 185}, {20, 48, 54}, {16, 38, 44}, {11, 27, 32}, {33, 47, 50}, {104, 168, 138}, WeatherType::Fireflies,    SceneryStyle::Bamboo},
		{"MISTY KOI FALLS", {18, 36, 56}, {37, 71, 96}, {222, 238, 255}, {24, 52, 76}, {19, 41, 62}, {14, 30, 46}, {35, 51, 64}, {110, 178, 198}, WeatherType::Rain,         SceneryStyle::Waterfall},
		{"SAKURA SHRINE",   {44, 24, 52}, {88, 51, 86}, {255, 224, 220}, {52, 30, 62}, {40, 23, 50}, {28, 16, 36}, {46, 35, 52}, {232, 146, 175}, WeatherType::Sakura,       SceneryStyle::Temple},
		{"LANTERN VILLAGE", {34, 25, 44}, {74, 50, 66}, {255, 220, 165}, {44, 33, 54}, {34, 25, 42}, {23, 17, 30}, {45, 38, 46}, {242, 180, 102}, WeatherType::Fireflies,    SceneryStyle::Temple},
		{"RAINY PAGODA",    {18, 26, 40}, {38, 55, 78}, {190, 210, 232}, {25, 36, 54}, {19, 28, 42}, {13, 20, 31}, {33, 42, 54}, {122, 166, 204}, WeatherType::Rain,         SceneryStyle::Temple},
		{"MOSSY CAVERN",    {16, 28, 32}, {33, 56, 58}, {175, 232, 205}, {22, 42, 44}, {17, 33, 35}, {12, 23, 25}, {31, 44, 42}, {95, 178, 134},  WeatherType::Fireflies,    SceneryStyle::Cavern},
		{"AUTUMN VALLEY",   {48, 28, 24}, {96, 57, 41}, {255, 216, 166}, {58, 36, 30}, {46, 28, 23}, {33, 20, 16}, {51, 37, 32}, {224, 135, 76},  WeatherType::AutumnLeaves, SceneryStyle::Bamboo},
		{"HAUNTED TORII",   {20, 26, 34}, {43, 55, 62}, {205, 245, 226}, {27, 38, 44}, {21, 30, 35}, {14, 21, 25}, {32, 41, 45}, {125, 205, 178}, WeatherType::Ash,          SceneryStyle::Temple},
		{"SNOWSTORM PASS",  {25, 40, 58}, {56, 81, 108},{236, 246, 255}, {36, 55, 78}, {28, 44, 64}, {20, 32, 48}, {46, 62, 78}, {188, 224, 246}, WeatherType::Snow,         SceneryStyle::Bamboo},
		{"OBSIDIAN GATE",   {24, 20, 34}, {52, 40, 66}, {220, 170, 255}, {34, 28, 48}, {26, 21, 38}, {18, 14, 27}, {34, 30, 44}, {180, 122, 235}, WeatherType::VoidSparks,   SceneryStyle::Citadel},
		{"SKY TEMPLE",      {36, 50, 78}, {78, 98, 134},{255, 244, 208}, {48, 64, 96}, {38, 51, 78}, {27, 37, 58}, {50, 61, 82}, {235, 210, 145}, WeatherType::Sakura,       SceneryStyle::Temple},
		{"BURNING DOJO",    {52, 22, 20}, {108, 46, 34},{255, 186, 130}, {66, 30, 25}, {52, 23, 19}, {36, 16, 14}, {54, 32, 28}, {245, 118, 66},  WeatherType::Embers,       SceneryStyle::Temple},
		{"CRYSTAL GORGE",   {28, 24, 54}, {58, 52, 102},{198, 232, 255}, {38, 34, 72}, {30, 26, 58}, {21, 18, 42}, {38, 38, 64}, {140, 212, 255}, WeatherType::VoidSparks,   SceneryStyle::Cavern},
		{"SHADOW BRIDGE",   {18, 18, 36}, {40, 38, 72}, {210, 205, 245}, {25, 24, 48}, {19, 18, 38}, {13, 12, 27}, {28, 29, 44}, {152, 144, 224}, WeatherType::Ash,          SceneryStyle::Citadel},
		{"SHOGUN CITADEL",  {52, 18, 28}, {104, 34, 48},{255, 140, 135}, {64, 24, 35}, {48, 18, 27}, {32, 12, 18}, {46, 26, 32}, {244, 86, 98},   WeatherType::Embers,       SceneryStyle::Citadel}
	}};

			enum class EnemyType
		{
			Ronin,
			ShurikenAcolyte,
			ShadowBrute,
			BossOni,
			BossKunoichi,
			BossShogun,
			SkeletonBat
		};

	enum class BossAction
	{
		Chase,
		TelegraphOrb,
		TelegraphDash,
		Dashing,
		TelegraphLeap,
		Leaping
	};

	struct Enemy
	{
		sf::Vector2f position{};
		sf::Vector2f velocity{};
		float health = 2.f;
		float maxHealth = 2.f;
		float speed = 62.f;
		float hitFlash = 0.f;
		float attackTimer = 0.f;
		float telegraphTimer = 0.f;
		float stunTimer = 0.f;
		float chillTimer = 0.f;
		float animTimer = 0.f;
		float diveTimer = 0.f;
		float deathTimer = -1.f;
		float patrolMinX = 0.f;
		float patrolMaxX = WorldWidth;
		float dashDir = 1.f;
		int attackPattern = 0;
		EnemyType type = EnemyType::Ronin;
		BossAction bossAction = BossAction::Chase;
		bool facingRight = false;
		bool grounded = true;
		bool meleeWinding = false;
		bool boss = false;
		bool alive = true;
	};

	inline sf::Vector2f enemyHitboxSize(const Enemy& enemy)
	{
		if (enemy.boss) return {68.f, 88.f};
		if (enemy.type == EnemyType::ShadowBrute) return {52.f, 64.f};
		if (enemy.type == EnemyType::SkeletonBat) return {46.f, 40.f};
		return {42.f, 54.f};
	}

	struct Projectile
	{
		sf::Vector2f position{};
		sf::Vector2f velocity{};
		float rotation = 0.f;
		float damage = 1.f;
		float radius = 8.f;
		int pierceLeft = 1;
		float chillDuration = 0.f;
		sf::Color tintColor{98, 242, 231};
		bool fromPlayer = true;
		bool parried = false;
		bool isBossOrb = false;
		bool isArrow = false;
		bool isCrit = false;
		bool alive = true;
		bool isOrb = false;
	};

	struct Particle
	{
		sf::Vector2f position{};
		sf::Vector2f velocity{};
		sf::Color color{};
		float size = 3.f;
		float life = 0.45f;
		float maxLife = 0.45f;
		float gravity = 280.f;
		bool additive = false;
	};

	struct Afterimage
	{
		sf::Vector2f position{};
		sf::Color color{};
		AvatarClass avatar = AvatarClass::Shinobi;
		int row = 7;
		int col = 0;
		bool facingRight = true;
		bool crouch = false;
		float life = 0.22f;
		float maxLife = 0.22f;
	};

	struct FloatingText
	{
		sf::Vector2f position{};
		sf::Vector2f velocity{0.f, -55.f};
		std::string text;
		sf::Color color{};
		unsigned size = 15;
		float life = 0.85f;
		float maxLife = 0.85f;
	};

	struct CollectibleCoin
	{
		sf::Vector2f position{};
		float bobPhase = 0.f;
		bool collected = false;
		float collectAnimTimer = -1.f;
	};

	enum class PickupType { Heart, ShurikenPack, ChakraOrb };

	struct Pickup
	{
		sf::Vector2f position{};
		PickupType type = PickupType::Heart;
		float bobPhase = 0.f;
		bool collected = false;
	};

	struct Checkpoint
	{
		sf::Vector2f position{};
		bool activated = false;
	};

	enum class HazardType { Spikes, Saw, Flame, CeilingSpikes, SwingingMace, ArrowTrap };

	struct Hazard
	{
		sf::FloatRect bounds{};
		HazardType type = HazardType::Spikes;
		float phase = 0.f;
		bool spectral = false;   // spirit-fire variant used by the late dungeons
		float timer = 0.f;       // arrow launcher reload
		float pivotX = 0.f;      // swinging mace hinge
		float pivotY = 0.f;
		float chainLength = 0.f;
		float swingAngle = 0.f;
		bool facingRight = false;
		sf::Vector2f origin{};   // patrol anchor for sliding blades
		float travel = 0.f;
	};

	// Ground dressing taken from the obstacle sheet: crates, barrels, lanterns,
	// clan banners and cherry trees lining the walkway.
	enum class PropType
	{
		Crate, TallCrate, CrateBanner, Barrel, Pot,
		SpikedFence, BannerPost, LanternTower, CherryTree, StoneLantern
	};

	struct Prop
	{
		sf::Vector2f position{};   // base centre, resting on the ground
		PropType type = PropType::Crate;
	};

	struct Platform
	{
		sf::FloatRect bounds{};
		sf::Color tint = sf::Color::White;
		bool isGround = false;
		bool oneWay = false;
		bool moving = false;
		sf::Vector2f origin{};
		sf::Vector2f deltaLastFrame{};
		float moveRangeX = 0.f;
		float moveRangeY = 0.f;
		float moveSpeed = 1.f;
		float phase = 0.f;
	};

	struct WeatherParticle
	{
		sf::Vector2f position{};
		sf::Vector2f velocity{};
		float size = 4.f;
		float phase = 0.f;
		float alpha = 180.f;
	};

	enum class Screen
	{
		Title,
		StorySelect,
		StoryIntro,
		ModeSelect,
		Lobby,
		CharacterSelect,
		Map,
		WeaponShop,
		Inventory,
		SkinShop,
		Forge,
		Playing,
		Settings,
		Controls,
		GameOver,
		LevelComplete,
		Victory,
		Ending,
		Loading
	};

	enum class GameMode { Normal, Nightmare, Endless };

	enum class SoundEffect
	{
		Jump,
		Slash,
		BowShot,
		Shuriken,
		Shield,
		Parry,
		Hit,
		EnemyHit,
		Coin,
		Dash,
		Pickup,
		BossWarn,
		Victory,
		Ultimate,
		Count
	};

	// UI palette taken from the purple shinobi kit (deep violet lacquer, bright violet trim).
	namespace ui
	{
		inline const sf::Color Panel{46, 20, 70};
		inline const sf::Color PanelDeep{22, 10, 38};
		inline const sf::Color Border{156, 92, 230};
		inline const sf::Color BorderBright{216, 170, 255};
		inline const sf::Color Accent{188, 124, 255};
		inline const sf::Color Text{238, 228, 250};
		inline const sf::Color TextDim{180, 158, 208};
		inline const sf::Color HpFill{232, 44, 66};
		inline const sf::Color HpEdge{255, 138, 150};
		inline const sf::Color MpFill{58, 156, 246};
		inline const sf::Color MpEdge{148, 214, 255};
		inline const sf::Color Track{26, 12, 42};
		inline const sf::Color Gold{255, 208, 104};
	}

	// Flavour tips that rotate on the opening loading screen.
	namespace loading
	{
		inline const std::array<const char*, 8> Tips{{
			"TIP  PRESS F ON THE EXACT FRAME OF AN ATTACK FOR A PERFECT PARRY.",
			"TIP  SHIFT DASHES THROUGH BLADE ARCS WITHOUT TAKING DAMAGE.",
			"TIP  SKELETON BATS DIVE AFTER A TELEGRAPH - DASH UNDER THEM.",
			"TIP  FINISH A THREE-HIT COMBO TO REFUND ONE SHURIKEN.",
			"TIP  FILL THE ULTIMATE BAR, THEN PRESS E FOR PHANTOM BLITZ.",
			"TIP  MARKSMAN ARROWS PIERCE MORE TARGETS WITH HIGHER BOWS.",
			"TIP  THE VOID DRAGON KATANA DRINKS ONE HP EVERY SIX KILLS.",
			"TIP  ENDLESS MODE PAYS MORE COINS THE DEEPER YOU SURVIVE."
		}};
	}

	inline sf::FloatRect makeRect(float x, float y, float width, float height)
	{
		return sf::FloatRect({x, y}, {width, height});
	}

	inline bool overlaps(const sf::FloatRect& a, const sf::FloatRect& b)
	{
		return a.position.x < b.position.x + b.size.x && a.position.x + a.size.x > b.position.x &&
			a.position.y < b.position.y + b.size.y && a.position.y + a.size.y > b.position.y;
	}

	inline float lerp(float a, float b, float t)
	{
		return a + (b - a) * t;
	}

	inline sf::Color lerpColor(sf::Color a, sf::Color b, float t)
	{
		const float clamped = std::clamp(t, 0.f, 1.f);
		return {
			static_cast<std::uint8_t>(lerp(static_cast<float>(a.r), static_cast<float>(b.r), clamped)),
			static_cast<std::uint8_t>(lerp(static_cast<float>(a.g), static_cast<float>(b.g), clamped)),
			static_cast<std::uint8_t>(lerp(static_cast<float>(a.b), static_cast<float>(b.b), clamped)),
			static_cast<std::uint8_t>(lerp(static_cast<float>(a.a), static_cast<float>(b.a), clamped))
		};
	}

	inline void drawRect(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size, sf::Color color)
	{
		sf::RectangleShape shape(size);
		shape.setPosition(position);
		shape.setFillColor(color);
		window.draw(shape);
	}

	inline void drawGradientV(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size, sf::Color top, sf::Color bottom)
	{
		sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
		quad[0] = {{position.x, position.y}, top};
		quad[1] = {{position.x + size.x, position.y}, top};
		quad[2] = {{position.x, position.y + size.y}, bottom};
		quad[3] = {{position.x + size.x, position.y + size.y}, bottom};
		window.draw(quad);
	}

	inline void drawGlow(sf::RenderTarget& window, sf::Vector2f center, float radius, sf::Color color)
	{
		sf::CircleShape glow(radius);
		glow.setOrigin({radius, radius});
		glow.setPosition(center);
		glow.setFillColor(color);
		window.draw(glow, sf::RenderStates(sf::BlendAdd));
	}

	// Soft halo built from stacked discs so light pools fade out instead of
	// showing a hard circular rim against the night sky.
	inline void drawSoftGlow(sf::RenderTarget& window, sf::Vector2f center, float radius, sf::Color color)
	{
		const int steps = 12;
		for (int i = 0; i < steps; ++i)
		{
			const float t = 1.f - static_cast<float>(i) / static_cast<float>(steps);
			sf::Color c = color;
			c.a = static_cast<std::uint8_t>(std::min(255.f, static_cast<float>(color.a) * 0.12f));
			drawGlow(window, center, radius * t, c);
		}
	}

	// Royal Magic palette taken from the princess skill sheet: violet sigils
	// with a pale crown-white highlight.
	namespace royal
	{
		inline const sf::Color Magic{206, 132, 255};
		inline const sf::Color MagicBright{238, 200, 255};
	}

	// Crown sigil shared by her projectile and her ultimate. Built from convex
	// spikes plus a band so it stays crisp at any size.
	inline void drawCrownGlyph(sf::RenderTarget& window, sf::Vector2f center, float size, sf::Color color)
	{
		const float w = size;
		const float h = size * 0.80f;
		const auto spike = [&](sf::Vector2f a, sf::Vector2f b, sf::Vector2f c)
		{
			sf::ConvexShape tri(3);
			tri.setPoint(0, a);
			tri.setPoint(1, b);
			tri.setPoint(2, c);
			tri.setFillColor(color);
			window.draw(tri, sf::RenderStates(sf::BlendAdd));
		};
		spike({center.x - w * 0.5f, center.y - h * 0.12f},
			{center.x - w * 0.5f, center.y + h * 0.30f},
			{center.x - w * 0.18f, center.y + h * 0.16f});
		spike({center.x + w * 0.5f, center.y - h * 0.12f},
			{center.x + w * 0.5f, center.y + h * 0.30f},
			{center.x + w * 0.18f, center.y + h * 0.16f});
		spike({center.x, center.y - h * 0.52f},
			{center.x + w * 0.22f, center.y + h * 0.16f},
			{center.x - w * 0.22f, center.y + h * 0.16f});

		sf::RectangleShape band({w, h * 0.16f});
		band.setOrigin({w * 0.5f, 0.f});
		band.setPosition({center.x, center.y + h * 0.28f});
		band.setFillColor(color);
		window.draw(band, sf::RenderStates(sf::BlendAdd));
	}

	inline void drawPanel(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
		sf::Color fill, sf::Color border, float borderThickness = 1.5f)
	{
		drawRect(window, position + sf::Vector2f(4.f, 6.f), size, {0, 0, 0, 105});
		sf::RectangleShape shape(size);
		shape.setPosition(position);
		shape.setFillColor(fill);
		shape.setOutlineThickness(borderThickness);
		shape.setOutlineColor(border);
		window.draw(shape);
	}

	// Traditional Shinobi Lacquer Panel with corner filigree brackets and inner bevel
	inline void drawNinjaPanel(sf::RenderTarget& window, sf::Vector2f position, sf::Vector2f size,
		sf::Color topFill, sf::Color bottomFill, sf::Color border, sf::Color cornerAccent, bool active = false)
	{
		// Every lacquer panel is pulled onto the violet UI kit palette so the whole
		// interface reads as one purple set, while call-site hues still tint it slightly.
		topFill = lerpColor(ui::Panel, topFill, 0.16f);
		bottomFill = lerpColor(ui::PanelDeep, bottomFill, 0.16f);
		border = lerpColor(active ? ui::BorderBright : ui::Border, border, 0.3f);
		cornerAccent = lerpColor(ui::Accent, cornerAccent, 0.32f);

		if (active)
		{
			drawRect(window, position - sf::Vector2f(3.f, 3.f), size + sf::Vector2f(6.f, 6.f),
				{ui::Accent.r, ui::Accent.g, ui::Accent.b, 45});
		}

		drawRect(window, position + sf::Vector2f(5.f, 7.f), size, {0, 0, 0, 125});
		drawGradientV(window, position, size, topFill, bottomFill);

		sf::RectangleShape outer(size);
		outer.setPosition(position);
		outer.setFillColor(sf::Color::Transparent);
		outer.setOutlineThickness(active ? 2.f : 1.2f);
		outer.setOutlineColor(border);
		window.draw(outer);

		if (size.x > 30.f && size.y > 24.f)
		{
			sf::RectangleShape inner(size - sf::Vector2f(8.f, 8.f));
			inner.setPosition(position + sf::Vector2f(4.f, 4.f));
			inner.setFillColor(sf::Color::Transparent);
			inner.setOutlineThickness(1.f);
			inner.setOutlineColor({cornerAccent.r, cornerAccent.g, cornerAccent.b, active ? static_cast<std::uint8_t>(95) : static_cast<std::uint8_t>(38)});
			window.draw(inner);
		}

		// Corner L-brackets
		const float arm = std::min(14.f, std::min(size.x, size.y) * 0.28f);
		const float t = 2.5f;
		const sf::Color c = active ? cornerAccent : sf::Color(cornerAccent.r, cornerAccent.g, cornerAccent.b, 175);
		// Top-left
		drawRect(window, position, {arm, t}, c);
		drawRect(window, position, {t, arm}, c);
		// Top-right
		drawRect(window, {position.x + size.x - arm, position.y}, {arm, t}, c);
		drawRect(window, {position.x + size.x - t, position.y}, {t, arm}, c);
		// Bottom-left
		drawRect(window, {position.x, position.y + size.y - t}, {arm, t}, c);
		drawRect(window, {position.x, position.y + size.y - arm}, {t, arm}, c);
		// Bottom-right
		drawRect(window, {position.x + size.x - arm, position.y + size.y - t}, {arm, t}, c);
		drawRect(window, {position.x + size.x - t, position.y + size.y - arm}, {t, arm}, c);
	}

	inline void drawKatanaDivider(sf::RenderTarget& window, sf::Vector2f start, float length, sf::Color accent)
	{
		accent = lerpColor(ui::Accent, accent, 0.3f);
		drawRect(window, start, {length, 2.f}, {accent.r, accent.g, accent.b, 175});
		drawRect(window, {start.x + 14.f, start.y - 5.f}, {4.f, 12.f}, {225, 200, 130});
		sf::ConvexShape tip(3);
		tip.setPoint(0, {start.x + length, start.y});
		tip.setPoint(1, {start.x + length + 16.f, start.y + 1.f});
		tip.setPoint(2, {start.x + length, start.y + 3.f});
		tip.setFillColor({235, 245, 248});
		window.draw(tip);
	}

	inline void drawShurikenGlyph(sf::RenderTarget& window, sf::Vector2f center, float radius, float angleDeg, sf::Color color)
	{
		sf::CircleShape star(radius, 4);
		star.setOrigin({radius, radius});
		star.setPosition(center);
		star.setRotation(sf::degrees(angleDeg));
		star.setFillColor(color);
		window.draw(star);
		sf::CircleShape hole(radius * 0.28f);
		hole.setOrigin({radius * 0.28f, radius * 0.28f});
		hole.setPosition(center);
		hole.setFillColor({12, 18, 26});
		window.draw(hole);
	}

	inline void drawKatanaIcon(sf::RenderTarget& window, sf::Vector2f center, float scale, const WeaponDef& w)
	{
		drawGlow(window, center, 26.f * scale, {w.glowColor.r, w.glowColor.g, w.glowColor.b, 48});
		// Blade
		sf::RectangleShape blade({54.f * scale, 4.2f * scale});
		blade.setOrigin({22.f * scale, 2.1f * scale});
		blade.setPosition(center);
		blade.setRotation(sf::degrees(-24.f));
		blade.setFillColor(w.bladeColor);
		blade.setOutlineThickness(1.f);
		blade.setOutlineColor(w.glowColor);
		window.draw(blade);
		// Tsuba guard & grip
		sf::RectangleShape guard({4.f * scale, 13.f * scale});
		guard.setOrigin({2.f * scale, 6.5f * scale});
		guard.setPosition(center + sf::Vector2f(-18.f * scale, 8.f * scale));
		guard.setRotation(sf::degrees(-24.f));
		guard.setFillColor({235, 200, 118});
		window.draw(guard);
		sf::RectangleShape hilt({16.f * scale, 4.5f * scale});
		hilt.setOrigin({16.f * scale, 2.25f * scale});
		hilt.setPosition(center + sf::Vector2f(-19.f * scale, 8.5f * scale));
		hilt.setRotation(sf::degrees(-24.f));
		hilt.setFillColor({38, 28, 34});
		window.draw(hilt);
	}

	inline void drawBowIcon(sf::RenderTarget& window, sf::Vector2f center, float scale, const WeaponDef& w)
	{
		drawGlow(window, center, 26.f * scale, {w.glowColor.r, w.glowColor.g, w.glowColor.b, 48});
		// Upper & lower curved limbs
		sf::RectangleShape upper({4.5f * scale, 26.f * scale});
		upper.setOrigin({2.25f * scale, 26.f * scale});
		upper.setPosition(center + sf::Vector2f(4.f * scale, 0.f));
		upper.setRotation(sf::degrees(-26.f));
		upper.setFillColor(w.bladeColor);
		window.draw(upper);

		sf::RectangleShape lower({4.5f * scale, 26.f * scale});
		lower.setOrigin({2.25f * scale, 0.f});
		lower.setPosition(center + sf::Vector2f(4.f * scale, 0.f));
		lower.setRotation(sf::degrees(26.f));
		lower.setFillColor(w.bladeColor);
		window.draw(lower);

		// Bowstring
		sf::RectangleShape str({1.4f * scale, 44.f * scale});
		str.setOrigin({0.7f * scale, 22.f * scale});
		str.setPosition(center + sf::Vector2f(-6.f * scale, 0.f));
		str.setFillColor({220, 236, 240, 200});
		window.draw(str);

		// Nocked energy arrow
		sf::RectangleShape arrow({34.f * scale, 2.4f * scale});
		arrow.setOrigin({10.f * scale, 1.2f * scale});
		arrow.setPosition(center);
		arrow.setFillColor(w.glowColor);
		window.draw(arrow);
	}

	inline void drawText(sf::RenderTarget& window, const sf::Font& font, const std::string& value,
		unsigned size, sf::Vector2f position, sf::Color color = {232, 241, 238})
	{
		sf::Text text(font, value, size);
		text.setFillColor(color);
		text.setPosition(position);
		window.draw(text);
	}

	inline void drawShadowText(sf::RenderTarget& window, const sf::Font& font, const std::string& value,
		unsigned size, sf::Vector2f position, sf::Color color = {232, 241, 238}, sf::Vector2f shadowOffset = {2.f, 2.f})
	{
		sf::Text shadow(font, value, size);
		shadow.setFillColor({6, 10, 16, 195});
		shadow.setPosition(position + shadowOffset);
		window.draw(shadow);

		sf::Text text(font, value, size);
		text.setFillColor(color);
		text.setPosition(position);
		window.draw(text);
	}

	inline void drawCenteredText(sf::RenderTarget& window, const sf::Font& font, const std::string& value,
		unsigned size, sf::Vector2f center, sf::Color color = {232, 241, 238}, bool withShadow = true)
	{
		sf::Text text(font, value, size);
		const sf::FloatRect bounds = text.getLocalBounds();
		const sf::Vector2f pos{
			center.x - (bounds.position.x + bounds.size.x * 0.5f),
			center.y - (bounds.position.y + bounds.size.y * 0.5f)
		};
		if (withShadow)
		{
			sf::Text shadow(font, value, size);
			shadow.setFillColor({6, 10, 16, 195});
			shadow.setPosition(pos + sf::Vector2f(2.f, 2.f));
			window.draw(shadow);
		}
		text.setFillColor(color);
		text.setPosition(pos);
		window.draw(text);
	}
}
