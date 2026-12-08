#include "AssetManager.h"
#include <algorithm>
#include <cmath>
#include <iostream>

	namespace ninja_lirux
	{
		namespace
		{
			// The princess art is magenta and purple instead of the shinobi's
			// blue-violet kit, so her palette shift keys off the red channel.
			sf::Image recolorPrincessToSkin(const sf::Image& source, const Skin& skin)
			{
				sf::Image recolored = source;
				const sf::Vector2u size = source.getSize();
				for (unsigned y = 0; y < size.y; ++y)
				{
					for (unsigned x = 0; x < size.x; ++x)
					{
						const sf::Color px = source.getPixel({x, y});
						if (px.a == 0) continue;

						const unsigned darkest = std::min({px.r, px.g, px.b});
						if (darkest > 196) continue;                        // white gown trim, sparkles
						if (px.r > 150 && px.g > 96 && px.b < 120 && px.r > px.b + 40) continue;   // crown gold
						if (px.r > 150 && px.g > 90 && px.b > 70 && px.r > px.b + 45 && px.g > px.b) continue; // skin

						const bool magentaDress = px.r > px.g + 26;
						const bool violetHair = px.b > px.r + 8 && px.b > px.g + 12;
						if (!magentaDress && !violetHair) continue;

						const float brightness = static_cast<float>(px.r + px.g + px.b) / 3.f;
						if (brightness > 145.f)
						{
							const float glowMix = std::clamp((brightness - 145.f) / 95.f, 0.f, 1.f);
							const sf::Color target = lerpColor(skin.accent, skin.trail, glowMix);
							recolored.setPixel({x, y}, {target.r, target.g, target.b, px.a});
						}
						else
						{
							const float accentMix = std::clamp((brightness - 30.f) / 98.f, 0.f, 0.78f);
							const sf::Color target = lerpColor(skin.suit, skin.accent, accentMix);
							recolored.setPixel({x, y}, {target.r, target.g, target.b, px.a});
						}
					}
				}
				return recolored;
			}

			struct LoadingStageDef
			{
				const char* label;
				float weight;
			};

			// Ordered loading jobs for the opening screen. The weight is roughly the
			// milliseconds the job costs, so the bar advances at an honest pace.
			constexpr std::array<LoadingStageDef, 21> LoadingStages{{
				{"PAINTING THE NEON MOON", 4.f},
				{"INKING THE COIN VAULT", 3.f},
				{"CARVING THE BAMBOO LEDGES", 2.f},
				{"FORGING THE BLADE MODELS", 2.f},
				{"SUMMONING THE RONIN", 4.f},
				{"AWAKENING THE ONI WARDENS", 4.f},
				{"WAKING THE SKELETON BATS", 4.f},
				{"STRINGING THE MARKSMAN'S BOW", 5.f},
				{"DYEING THE MARKSMAN - MIDNIGHT", 7.f},
				{"DYEING THE MARKSMAN - BLOOD-MOON", 7.f},
				{"DYEING THE MARKSMAN - JADE WIND", 7.f},
				{"DYEING THE MARKSMAN - CYBER-LIRUX", 7.f},
				{"DYEING THE MARKSMAN - FROST SPIRIT", 7.f},
				{"GRINDING THE SHADOW INK", 5.f},
				{"DYEING THE SHINOBI - MIDNIGHT", 9.f},
				{"DYEING THE SHINOBI - BLOOD-MOON", 9.f},
				{"DYEING THE SHINOBI - JADE WIND", 9.f},
				{"DYEING THE SHINOBI - CYBER-LIRUX", 9.f},
				{"DYEING THE SHINOBI - FROST SPIRIT", 9.f},
				{"CROWNING THE MOON PRINCESS", 5.f},
				{"PAINTING THE HAPPY ENDING", 6.f}
			}};

			struct ArtRect
			{
				int x;
				int y;
				int w;
				int h;
			};

			// Tight sprite boxes inside assets/Ninja Trap Atlas.png, indexed by ArtSprite.
			constexpr std::array<ArtRect, 20> ArtRects{{
				{6, 6, 180, 113},     // SpikeStrip
				{192, 6, 210, 115},   // VoidSpikes
				{783, 6, 170, 153},   // FireStrip
				{408, 6, 140, 130},   // HangingSpikes
				{644, 6, 133, 153},   // Saw
				{554, 6, 84, 183},    // Mace
				{875, 385, 94, 98},   // MaceBall
				{6, 195, 125, 138},   // Brazier
				{137, 195, 125, 145}, // VoidBrazier
				{275, 655, 90, 88},   // ArrowBox
				{473, 195, 97, 93},   // Crate
				{576, 195, 100, 150}, // TallCrate
				{682, 195, 107, 184}, // CrateBanner
				{795, 195, 101, 123}, // Barrel
				{902, 195, 90, 111},  // Pot
				{6, 385, 178, 178},   // SpikedFence
				{190, 385, 142, 218}, // BannerPost
				{338, 385, 142, 228}, // LanternTower
				{486, 385, 242, 264}, // CherryTree
				{734, 385, 135, 199}  // StoneLantern
			}};

			// Shift every purple tone of an artwork onto the chosen skin palette,
			// the same way the ninja sheets are recoloured.
			sf::Image recolorToSkin(const sf::Image& source, const Skin& skin)
			{
				sf::Image recolored = source;
				const sf::Vector2u size = source.getSize();
				for (unsigned y = 0; y < size.y; ++y)
				{
					for (unsigned x = 0; x < size.x; ++x)
					{
						const sf::Color px = source.getPixel({x, y});
						if (px.a == 0) continue;

						const unsigned strongest = std::max({px.r, px.g, px.b});
						const unsigned weakest = std::min({px.r, px.g, px.b});
						const bool purpleTone = px.b > px.r + 10 && px.b > px.g + 6 && (strongest - weakest) > 16;
						if (!purpleTone) continue;

						const float brightness = static_cast<float>(px.r + px.g + px.b) / 3.f;
						if (brightness > 145.f)
						{
							const float glowMix = std::clamp((brightness - 145.f) / 95.f, 0.f, 1.f);
							const sf::Color target = lerpColor(skin.accent, skin.trail, glowMix);
							recolored.setPixel({x, y}, {target.r, target.g, target.b, px.a});
						}
						else
						{
							const float accentMix = std::clamp((brightness - 30.f) / 98.f, 0.f, 0.78f);
							const sf::Color target = lerpColor(skin.suit, skin.accent, accentMix);
							recolored.setPixel({x, y}, {target.r, target.g, target.b, px.a});
						}
					}
				}
				return recolored;
			}
		}

		bool AssetManager::loadAll()
	{
		beginLoading();
		while (loadNextStage()) {}
		return true;
	}

	void AssetManager::beginLoading()
	{
		loadCursor = 0;
		loadStageCount = static_cast<int>(LoadingStages.size());
		loadDoneWeight = 0.f;
		loadTotalWeight = 0.f;
		for (const auto& stage : LoadingStages) loadTotalWeight += stage.weight;
	}

	bool AssetManager::loadNextStage()
	{
		if (loadCursor >= loadStageCount) return false;
		const int stage = loadCursor++;

		switch (stage)
		{
		case 0:
			titleArtLoaded = loadTextureFromCandidates(titleArt, {{
				"assets\\Ninja Lirux 2.0 Neon Moonlit Logo.png",
				"Ninja Lirux 1.0\\assets\\Ninja Lirux 2.0 Neon Moonlit Logo.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Ninja Lirux 2.0 Neon Moonlit Logo.png",
				"..\\assets\\Ninja Lirux 2.0 Neon Moonlit Logo.png"
			}}, true);
			break;
		case 1:
			coinLoaded = loadTextureFromCandidates(coinTexture, {{
				"assets\\Neon Ninja Coin Sprite Sheet.png",
				"Ninja Lirux 1.0\\assets\\Neon Ninja Coin Sprite Sheet.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Neon Ninja Coin Sprite Sheet.png",
				"..\\assets\\Neon Ninja Coin Sprite Sheet.png"
			}});
			if (coinLoaded && (coinTexture.getSize().x < 1536 || coinTexture.getSize().y < 1024))
			{
				coinLoaded = false;
			}
			break;
		case 2:
			platformLoaded = loadTextureFromCandidates(platformTexture, {{
				"assets\\Moonlit Ninja Deck.png",
				"Ninja Lirux 1.0\\assets\\Moonlit Ninja Deck.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Moonlit Ninja Deck.png",
				"..\\assets\\Moonlit Ninja Deck.png"
			}});
			trapAtlasLoaded = loadTextureFromCandidates(trapAtlas, {{
				"assets\\Ninja Trap Atlas.png",
				"Ninja Lirux 1.0\\assets\\Ninja Trap Atlas.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Ninja Trap Atlas.png",
				"..\\assets\\Ninja Trap Atlas.png"
			}}, true);
			break;
		case 3:
			swordLoaded = loadTextureFromCandidates(swordTexture, {{
				"assets\\Sword_Model_.png",
				"Ninja Lirux 1.0\\assets\\Sword_Model_.png",
				"..\\..\\assets\\Sword_Model_.png",
				"..\\assets\\Sword_Model_.png"
			}});
			break;
		case 4:
			minionLoaded = loadTextureFromCandidates(minionTexture, {{
				"assets\\Enemy_minions_sprite.png",
				"Ninja Lirux 1.0\\assets\\Enemy_minions_sprite.png",
				"..\\..\\assets\\Enemy_minions_sprite.png",
				"..\\assets\\Enemy_minions_sprite.png"
			}});
			break;
		case 5:
			bossLoaded = loadTextureFromCandidates(bossTexture, {{
				"assets\\Enemy_Boss_sprite.png",
				"Ninja Lirux 1.0\\assets\\Enemy_Boss_sprite.png",
				"..\\..\\assets\\Enemy_Boss_sprite.png",
				"..\\assets\\Enemy_Boss_sprite.png"
			}});
			break;
		case 6:
			batLoaded = loadTextureFromCandidates(batTexture, {{
				"assets\\skeleton_bat_sheet.png",
				"Ninja Lirux 1.0\\assets\\skeleton_bat_sheet.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\skeleton_bat_sheet.png",
				"..\\assets\\skeleton_bat_sheet.png"
			}});
			if (batLoaded && (batTexture.getSize().x < 960 || batTexture.getSize().y < 1248))
			{
				std::cerr << "skeleton_bat_sheet.png is not the expected 960x1248 sheet; bats will draw as boxes.\n";
				batLoaded = false;
			}
			break;
		case 7:
			archerSourceReady = loadArcherSources();
			break;
		case 8:
		case 9:
		case 10:
		case 11:
		case 12:
			if (archerSourceReady) loadArcherSkin(static_cast<std::size_t>(stage - 8));
			if (stage == 12)
			{
				archerLoaded = archerSourceReady;
				for (const auto& texture : archerTextures) archerLoaded = archerLoaded && texture != nullptr;
				arrowSpriteLoaded = arrowTextures[0] != nullptr;
			}
			break;
		case 13:
			avatarSourceReady = loadAvatarSource();
			break;
		case 14:
		case 15:
		case 16:
		case 17:
		case 18:
			if (avatarSourceReady) loadAvatarSkin(static_cast<std::size_t>(stage - 14));
			if (stage == 18)
			{
				avatarLoaded = avatarSourceReady;
				for (const auto& texture : avatarTextures) avatarLoaded = avatarLoaded && texture != nullptr;
			}
			break;
		case 19:
			princessIdleLoaded = loadTextureFromCandidates(princessIdle, {{
				"assets\\Princess Idle.png",
				"Ninja Lirux 1.0\\assets\\Princess Idle.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Princess Idle.png",
				"..\\assets\\Princess Idle.png"
			}});
			princessRescuedLoaded = loadTextureFromCandidates(princessRescued, {{
				"assets\\Princess Rescued.png",
				"Ninja Lirux 1.0\\assets\\Princess Rescued.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Princess Rescued.png",
				"..\\assets\\Princess Rescued.png"
			}});
			princessPortraitLoaded = loadTextureFromCandidates(princessPortrait, {{
				"assets\\Princess Portrait.png",
				"Ninja Lirux 1.0\\assets\\Princess Portrait.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Princess Portrait.png",
				"..\\assets\\Princess Portrait.png"
			}});
			break;
		case 20:
			endingArtLoaded = loadTextureFromCandidates(endingArt, {{
				"assets\\Moonlit Ninja and Princess Ending.png",
				"Ninja Lirux 1.0\\assets\\Moonlit Ninja and Princess Ending.png",
				"..\\..\\Ninja Lirux 1.0\\assets\\Moonlit Ninja and Princess Ending.png",
				"..\\assets\\Moonlit Ninja and Princess Ending.png"
			}}, true);
			loadPrincessPlayerSheets();
			break;
		default:
			break;
		}

		loadDoneWeight += LoadingStages[static_cast<std::size_t>(stage)].weight;
		return loadCursor < loadStageCount;
	}

	const char* AssetManager::loadingStageLabel(int index) const
	{
		if (loadStageCount <= 0) return "";
		const int clamped = std::clamp(index, 0, loadStageCount - 1);
		return LoadingStages[static_cast<std::size_t>(clamped)].label;
	}

	void AssetManager::drawPrincess(sf::RenderTarget& target, sf::Vector2f feetPos, float heightPx, bool rescued,
		bool facingRight, sf::Color tint) const
	{
		const sf::Texture& texture = rescued ? princessRescued : princessIdle;
		if (!(rescued ? princessRescuedLoaded : princessIdleLoaded)) return;

		const sf::Vector2u size = texture.getSize();
		const float scale = heightPx / static_cast<float>(size.y);
		sf::Sprite sprite(texture);
		sprite.setOrigin({static_cast<float>(size.x) * 0.5f, static_cast<float>(size.y)});
		sprite.setScale({facingRight ? scale : -scale, scale});
		sprite.setPosition(feetPos);
		sprite.setColor(tint);
		target.draw(sprite);
	}

	void AssetManager::drawPrincessPortrait(sf::RenderTarget& target, sf::Vector2f centerBottom, float heightPx,
		sf::Color tint) const
	{
		if (!princessPortraitLoaded) return;

		const sf::Vector2u size = princessPortrait.getSize();
		const float scale = heightPx / static_cast<float>(size.y);
		sf::Sprite sprite(princessPortrait);
		sprite.setOrigin({static_cast<float>(size.x) * 0.5f, static_cast<float>(size.y)});
		sprite.setScale({scale, scale});
		sprite.setPosition(centerBottom);
		sprite.setColor(tint);
		target.draw(sprite);
	}

	void AssetManager::drawTorch(sf::RenderTarget& target, sf::Vector2f basePos, float timeSec) const
	{
		if (!trapAtlasLoaded) return;
		const float flicker = 0.92f + 0.08f * std::sin(timeSec * 9.4f) + 0.04f * std::sin(timeSec * 21.f + 1.7f);
		drawSoftGlow(target, {basePos.x, basePos.y - 56.f}, 86.f * flicker, {255, 132, 70, 56});
		drawGlow(target, {basePos.x, basePos.y - 58.f}, 30.f * flicker, {255, 196, 120, 70});
		drawArtSprite(target, ArtSprite::Brazier, {basePos.x, basePos.y + 4.f}, 56.f, ArtAnchor::Bottom);
	}

	bool AssetManager::loadTextureFromCandidates(sf::Texture& texture, const std::array<const char*, 4>& paths, bool smooth)
	{
		for (const char* path : paths)
		{
			if (texture.loadFromFile(path))
			{
				texture.setSmooth(smooth);
				return true;
			}
		}
		return false;
	}

	void AssetManager::loadAvatarSheets()
	{
		if (!loadAvatarSource()) return;
		bool all = true;
		for (std::size_t s = 0; s < Skins.size(); ++s) all = loadAvatarSkin(s) && all;
		avatarLoaded = all;
	}

	bool AssetManager::loadAvatarSource()
	{
		const std::array<const char*, 4> paths{{
			"assets\\purple_ninja_sfml_spritesheet.png",
			"Ninja Lirux 1.0\\assets\\purple_ninja_sfml_spritesheet.png",
			"..\\..\\Ninja Lirux 1.0\\assets\\purple_ninja_sfml_spritesheet.png",
			"..\\assets\\purple_ninja_sfml_spritesheet.png"
		}};

		avatarSourceReady = false;
		for (const char* path : paths)
		{
			if (!avatarSource.loadFromFile(path)) continue;
			const sf::Vector2u size = avatarSource.getSize();
			if (size.x < 960 || size.y < 1560)
			{
				std::cerr << "Ninja sprite sheet smaller than 960x1560.\n";
				return false;
			}
			avatarSourceReady = true;
			return true;
		}

		std::cerr << "Unable to load purple_ninja_sfml_spritesheet.png; using fallback ninja.\n";
		return false;
	}

	bool AssetManager::loadAvatarSkin(std::size_t skinIndex)
	{
		if (!avatarSourceReady || skinIndex >= Skins.size()) return false;
		std::unique_ptr<sf::Texture> texture = std::make_unique<sf::Texture>();
		if (!texture->loadFromImage(recolorToSkin(avatarSource, Skins[skinIndex]))) return false;
		texture->setSmooth(false);
		avatarTextures[skinIndex] = std::move(texture);
		return true;
	}

	void AssetManager::loadArcherSheets()
	{
		if (!loadArcherSources()) return;
		bool all = true;
		for (std::size_t s = 0; s < Skins.size(); ++s) all = loadArcherSkin(s) && all;
		archerLoaded = all;
		arrowSpriteLoaded = arrowTextures[0] != nullptr;
	}

	bool AssetManager::loadArcherSources()
	{
		const std::array<const char*, 4> sheetPaths{{
			"assets\\archer_sheet.png",
			"Ninja Lirux 1.0\\assets\\archer_sheet.png",
			"..\\..\\Ninja Lirux 1.0\\assets\\archer_sheet.png",
			"..\\assets\\archer_sheet.png"
		}};
		const std::array<const char*, 4> arrowPaths{{
			"assets\\archer_arrow.png",
			"Ninja Lirux 1.0\\assets\\archer_arrow.png",
			"..\\..\\Ninja Lirux 1.0\\assets\\archer_arrow.png",
			"..\\assets\\archer_arrow.png"
		}};

		archerSourceReady = false;
		for (const char* path : sheetPaths)
		{
			if (!archerSource.loadFromFile(path)) continue;
			const sf::Vector2u size = archerSource.getSize();
			if (size.x < 850 || size.y < 1870)
			{
				std::cerr << "Unable to load the archer sprite sheet; using fallback marksman.\n";
				return false;
			}
			archerSourceReady = true;
			break;
		}
		if (!archerSourceReady)
		{
			std::cerr << "Unable to load the archer sprite sheet; using fallback marksman.\n";
			return false;
		}

		arrowSourceReady = false;
		for (const char* path : arrowPaths)
		{
			if (arrowSource.loadFromFile(path))
			{
				arrowSourceReady = true;
				break;
			}
		}
		return true;
	}

	bool AssetManager::loadArcherSkin(std::size_t skinIndex)
	{
		if (!archerSourceReady || skinIndex >= Skins.size()) return false;

		std::unique_ptr<sf::Texture> sheetTexture = std::make_unique<sf::Texture>();
		if (!sheetTexture->loadFromImage(recolorToSkin(archerSource, Skins[skinIndex]))) return false;
		sheetTexture->setSmooth(false);
		archerTextures[skinIndex] = std::move(sheetTexture);

		if (arrowSourceReady)
		{
			std::unique_ptr<sf::Texture> arrowTexture = std::make_unique<sf::Texture>();
			if (arrowTexture->loadFromImage(recolorToSkin(arrowSource, Skins[skinIndex])))
			{
				arrowTexture->setSmooth(false);
				arrowTextures[skinIndex] = std::move(arrowTexture);
			}
			else
			{
				arrowTextures[skinIndex].reset();
			}
		}
		return true;
	}

	namespace
	{
		// Row order of assets/archer_sheet.png (170x170 cells, feet at y=166).
		// 0 idle, 1 run, 2 walk, 3 jump, 4 attack, 5 skill,
		// 6 hurt, 7 die, 8 crouch, 9 guard, 10 throw
		std::pair<int, int> resolveArcherCell(NinjaAnimState state, float stateTime, float stateDuration)
		{
			const float progress = stateDuration > 0.f ? std::clamp(stateTime / stateDuration, 0.f, 0.999f) : 0.f;
			switch (state)
			{
			case NinjaAnimState::Idle:
				return {0, static_cast<int>(stateTime * 6.f) % 5};
			case NinjaAnimState::Run:
				return {1, static_cast<int>(stateTime * 14.f) % 5};
			case NinjaAnimState::Dash:
				return {1, static_cast<int>(stateTime * 18.f) % 5};
			case NinjaAnimState::Jump:
				return {3, std::clamp(static_cast<int>(progress * 3.f), 0, 2)};
			case NinjaAnimState::Fall:
				return {3, 2 + (static_cast<int>(stateTime * 8.f) % 2)};
			case NinjaAnimState::Slash1:
			case NinjaAnimState::Slash2:
			case NinjaAnimState::Slash3:
			case NinjaAnimState::Throw:
				return {4, std::clamp(static_cast<int>(progress * 5.f), 0, 4)};
			case NinjaAnimState::Guard:
				return {9, std::clamp(static_cast<int>(progress * 3.f), 0, 2)};
			case NinjaAnimState::Hurt:
				return {6, static_cast<int>(stateTime * 8.f) % 4};
			case NinjaAnimState::Death:
				return {7, std::clamp(static_cast<int>(progress * 5.f), 0, 4)};
			case NinjaAnimState::Crouch:
				return {8, static_cast<int>(stateTime * 6.f) % 2};
			}
			return {0, 0};
		}

		std::pair<int, int> resolveNinjaCell(NinjaAnimState state, float stateTime, float stateDuration)
		{
			const float progress = stateDuration > 0.f ? std::clamp(stateTime / stateDuration, 0.f, 0.999f) : 0.f;
			switch (state)
			{
			case NinjaAnimState::Idle:
				return {0, static_cast<int>(stateTime * 5.f) % 4};
			case NinjaAnimState::Run:
				return {1, static_cast<int>(stateTime * 12.f) % 6};
			case NinjaAnimState::Jump:
				return {3, std::min(3, static_cast<int>(stateTime * 10.f))};
			case NinjaAnimState::Fall:
				return {3, 4 + (static_cast<int>(stateTime * 6.f) % 2)};
			case NinjaAnimState::Slash1:
				return {5, std::min(5, 2 + static_cast<int>(progress * 4.f))};
			case NinjaAnimState::Slash2:
				return {5, std::max(0, 5 - static_cast<int>(progress * 4.f))};
			case NinjaAnimState::Slash3:
				return {6, std::min(5, static_cast<int>(progress * 6.f))};
			case NinjaAnimState::Dash:
				return {7, static_cast<int>(progress * 6.f) % 6};
			case NinjaAnimState::Guard:
				return {8, std::min(3, static_cast<int>(stateTime * 10.f) % 4)};
			case NinjaAnimState::Hurt:
				return {8, 4 + (static_cast<int>(stateTime * 10.f) % 2)};
			case NinjaAnimState::Death:
				return {9, std::min(5, static_cast<int>(progress * 6.f))};
			case NinjaAnimState::Crouch:
				return {10, static_cast<int>(stateTime * 5.f) % 3};
			case NinjaAnimState::Throw:
				return {12, std::min(5, static_cast<int>(progress * 6.f))};
			}
			return {0, 0};
		}
	}

	void AssetManager::drawAvatar(sf::RenderTarget& window, AvatarClass avatar, sf::Vector2f feetPos, float scale,
		int skinIndex, int katanaIndex, int bowIndex, NinjaAnimState state, float stateTime,
		float stateDuration, bool facingRight, sf::Color tint) const
	{
		(void)katanaIndex;
		if (avatar == AvatarClass::Princess)
		{
			drawPrincessPlayer(window, feetPos, scale, skinIndex, state, stateTime, stateDuration, facingRight, tint);
		}
		else if (avatar == AvatarClass::Marksman)
		{
			drawMarksmanSprite(window, feetPos, scale, skinIndex, bowIndex, state, stateTime, stateDuration, facingRight, tint);
		}
		else
		{
			drawNinjaSprite(window, feetPos, scale, skinIndex, state, stateTime, stateDuration, facingRight, tint);
		}
	}

	void AssetManager::drawNinjaSprite(sf::RenderTarget& window, sf::Vector2f feetPos, float scale,
		int skinIndex, NinjaAnimState state, float stateTime, float stateDuration,
		bool facingRight, sf::Color tint) const
	{
		const std::size_t sIdx = static_cast<std::size_t>(std::clamp(skinIndex, 0, static_cast<int>(Skins.size()) - 1));
		if (avatarLoaded && avatarTextures[sIdx])
		{
			const auto [row, col] = resolveNinjaCell(state, stateTime, stateDuration);
			constexpr float cellScale = 0.68f;
			const float originY = (state == NinjaAnimState::Crouch) ? 117.f : 108.f;
			sf::Sprite sprite(*avatarTextures[sIdx]);
			sprite.setTextureRect(sf::IntRect({col * 160, row * 120}, {160, 120}));
			sprite.setOrigin({78.f, originY});
			sprite.setScale({(facingRight ? 1.f : -1.f) * cellScale * scale, cellScale * scale});
			const float idleBob = (state == NinjaAnimState::Idle) ? std::sin(stateTime * 3.2f) * 1.2f * scale : 0.f;
			// Snap to whole pixels so fractional sheet scales never shimmer.
			sprite.setPosition({std::round(feetPos.x), std::round(feetPos.y + idleBob)});
			sprite.setColor(tint);
			window.draw(sprite);
			return;
		}

		const Skin& skin = Skins[sIdx];
		const float topY = feetPos.y - 62.f * scale;
		const float leftX = feetPos.x - 21.f * scale;
		drawRect(window, {leftX + 7.f * scale, topY + 22.f * scale}, {28.f * scale, 37.f * scale}, skin.suit);
		sf::CircleShape head(17.f * scale);
		head.setPosition({leftX + 6.f * scale, topY});
		head.setFillColor(skin.suit);
		window.draw(head);
		drawRect(window, {leftX + 7.f * scale, topY + 15.f * scale}, {29.f * scale, 7.f * scale}, skin.accent);
	}

	void AssetManager::drawMarksmanSprite(sf::RenderTarget& window, sf::Vector2f feetPos, float scale,
		int skinIndex, int bowIndex, NinjaAnimState state, float stateTime, float stateDuration,
		bool facingRight, sf::Color tint) const
	{
		const std::size_t sIdx = static_cast<std::size_t>(std::clamp(skinIndex, 0, static_cast<int>(Skins.size()) - 1));
		if (archerLoaded && archerTextures[sIdx])
		{
			const auto [row, col] = resolveArcherCell(state, stateTime, stateDuration);
			constexpr float cell = 170.f;
			constexpr float footY = 166.f;
			constexpr float sheetScale = 0.62f;
			sf::Sprite sprite(*archerTextures[sIdx]);
			sprite.setTextureRect(sf::IntRect({col * 170, row * 170}, {170, 170}));
			sprite.setOrigin({cell * 0.5f, footY});
			sprite.setScale({(facingRight ? 1.f : -1.f) * sheetScale * scale, sheetScale * scale});
			const float idleBob = (state == NinjaAnimState::Idle) ? std::sin(stateTime * 3.2f) * 1.1f * scale : 0.f;
			// Snap to whole pixels so fractional sheet scales never shimmer.
			sprite.setPosition({std::round(feetPos.x), std::round(feetPos.y + idleBob)});
			sprite.setColor(tint);
			window.draw(sprite);
			return;
		}

		const std::size_t bIdx = static_cast<std::size_t>(std::clamp(bowIndex, 0, static_cast<int>(Bows.size()) - 1));
		const Skin& skin = Skins[sIdx];
		const WeaponDef& bow = Bows[bIdx];
		const float dir = facingRight ? 1.f : -1.f;
		const float progress = stateDuration > 0.f ? std::clamp(stateTime / stateDuration, 0.f, 1.f) : 0.f;

		const auto applyTint = [tint](sf::Color c) -> sf::Color
		{
			return {
				static_cast<std::uint8_t>((static_cast<unsigned>(c.r) * tint.r) / 255u),
				static_cast<std::uint8_t>((static_cast<unsigned>(c.g) * tint.g) / 255u),
				static_cast<std::uint8_t>((static_cast<unsigned>(c.b) * tint.b) / 255u),
				static_cast<std::uint8_t>((static_cast<unsigned>(c.a) * tint.a) / 255u)
			};
		};

		const bool isCrouch = (state == NinjaAnimState::Crouch);
		const bool isRun = (state == NinjaAnimState::Run);
		const bool isDash = (state == NinjaAnimState::Dash);
		const bool isDeath = (state == NinjaAnimState::Death);
		const bool isShooting = (state == NinjaAnimState::Throw || state == NinjaAnimState::Slash1 || state == NinjaAnimState::Slash2 || state == NinjaAnimState::Slash3);
		const bool isMeleeSweep = (state == NinjaAnimState::Slash2);

		const float idleBob = (state == NinjaAnimState::Idle) ? std::sin(stateTime * 3.5f) * 1.6f * scale : 0.f;
		const float crouchOffset = isCrouch ? 16.f * scale : 0.f;
		const float leanAngle = isDash ? (22.f * dir) : (isRun ? (8.f * dir) : (isDeath ? (-72.f * dir) : 0.f));
		const sf::Vector2f hipPos{feetPos.x, feetPos.y - (isDeath ? 10.f : 23.f) * scale + crouchOffset * 0.5f + idleBob};

		// Flowing asymmetric shinobi cloak scarf behind assassin
		const float flutter = std::sin(stateTime * (isRun || isDash ? 18.f : 5.f)) * (isRun || isDash ? 6.f : 3.f) * scale;
		sf::ConvexShape scarf(4);
		scarf.setPoint(0, {hipPos.x - 4.f * dir * scale, hipPos.y - 20.f * scale});
		scarf.setPoint(1, {hipPos.x - (34.f + (isDash ? 20.f : 0.f)) * dir * scale, hipPos.y - 16.f * scale + flutter});
		scarf.setPoint(2, {hipPos.x - (42.f + (isDash ? 24.f : 0.f)) * dir * scale, hipPos.y - 4.f * scale - flutter * 0.6f});
		scarf.setPoint(3, {hipPos.x - 6.f * dir * scale, hipPos.y - 8.f * scale});
		scarf.setFillColor(applyTint(skin.accent));
		window.draw(scarf);

		// Quiver on back
		sf::RectangleShape quiver({7.f * scale, 22.f * scale});
		quiver.setOrigin({3.5f * scale, 11.f * scale});
		quiver.setPosition({hipPos.x - 10.f * dir * scale, hipPos.y - 14.f * scale});
		quiver.setRotation(sf::degrees(-22.f * dir));
		quiver.setFillColor(applyTint({48, 36, 34}));
		quiver.setOutlineThickness(1.f);
		quiver.setOutlineColor(applyTint(bow.bladeColor));
		window.draw(quiver);
		for (int a = 0; a < 3; ++a)
		{
			sf::CircleShape fletch(2.2f * scale, 3);
			fletch.setPosition({hipPos.x - (14.f + a * 2.f) * dir * scale, hipPos.y - (26.f - a * 1.5f) * scale});
			fletch.setFillColor(applyTint(bow.glowColor));
			window.draw(fletch);
		}

		// Articulated legs
		const float stride = isRun ? std::sin(stateTime * 15.f) * 10.f * scale
			: (state == NinjaAnimState::Jump || state == NinjaAnimState::Fall ? 6.f * scale : 0.f);
		auto drawLeg = [&](float offsetX, float liftY, sf::Color col)
		{
			sf::RectangleShape leg({7.5f * scale, (isCrouch ? 13.f : 22.f) * scale});
			leg.setOrigin({3.75f * scale, 0.f});
			leg.setPosition({hipPos.x + offsetX, hipPos.y - 2.f * scale});
			leg.setRotation(sf::degrees(offsetX * 1.3f + leanAngle * 0.4f));
			leg.setFillColor(applyTint(col));
			window.draw(leg);
			drawRect(window, {hipPos.x + offsetX - 4.f * scale, feetPos.y - 5.f * scale - liftY},
				{9.f * scale, 5.f * scale}, applyTint(skin.accent));
		};
		drawLeg(-4.f * scale - stride, isRun ? std::max(0.f, -stride * 0.5f) : 0.f, {22, 26, 36});
		drawLeg(4.f * scale + stride, isRun ? std::max(0.f, stride * 0.5f) : 0.f, skin.suit);

		// Hooded Assassin Torso & Mantle
		sf::ConvexShape cloak(4);
		cloak.setPoint(0, {hipPos.x - 10.f * scale, hipPos.y - 24.f * scale});
		cloak.setPoint(1, {hipPos.x + 11.f * scale, hipPos.y - 24.f * scale});
		cloak.setPoint(2, {hipPos.x + 14.f * scale, hipPos.y + 5.f * scale});
		cloak.setPoint(3, {hipPos.x - 14.f * scale, hipPos.y + 5.f * scale});
		cloak.setFillColor(applyTint(skin.suit));
		cloak.setOutlineThickness(1.f);
		cloak.setOutlineColor(applyTint({12, 16, 24}));
		window.draw(cloak);

		// Chest sash
		sf::RectangleShape sash({20.f * scale, 4.f * scale});
		sash.setOrigin({10.f * scale, 2.f * scale});
		sash.setPosition({hipPos.x, hipPos.y - 11.f * scale});
		sash.setRotation(sf::degrees(-18.f * dir));
		sash.setFillColor(applyTint(skin.accent));
		window.draw(sash);

		// Hooded Head & Glowing Assassin Visor
		const sf::Vector2f headCenter{hipPos.x + 2.f * dir * scale, hipPos.y - 31.f * scale};
		sf::CircleShape hood(12.5f * scale);
		hood.setOrigin({12.5f * scale, 12.5f * scale});
		hood.setPosition(headCenter);
		hood.setFillColor(applyTint(skin.suit));
		hood.setOutlineThickness(1.2f);
		hood.setOutlineColor(applyTint(skin.accent));
		window.draw(hood);

		// Sharp pointed hood peak at back
		sf::ConvexShape hoodTip(3);
		hoodTip.setPoint(0, {headCenter.x - 4.f * dir * scale, headCenter.y - 11.f * scale});
		hoodTip.setPoint(1, {headCenter.x - 18.f * dir * scale, headCenter.y - 7.f * scale});
		hoodTip.setPoint(2, {headCenter.x - 8.f * dir * scale, headCenter.y + 2.f * scale});
		hoodTip.setFillColor(applyTint(skin.suit));
		window.draw(hoodTip);

		// Dark face mask + glowing visor slit
		sf::RectangleShape faceMask({11.f * scale, 9.f * scale});
		faceMask.setPosition({headCenter.x + (facingRight ? 1.f : -12.f) * scale, headCenter.y - 4.f * scale});
		faceMask.setFillColor(applyTint({10, 14, 20}));
		window.draw(faceMask);

		sf::RectangleShape visorEye({7.f * scale, 3.f * scale});
		visorEye.setPosition({headCenter.x + (facingRight ? 4.f : -11.f) * scale, headCenter.y - 2.f * scale});
		visorEye.setFillColor(applyTint(bow.glowColor));
		window.draw(visorEye);

		// Equipped Recurve Bow held in front hand
		const sf::Vector2f bowHand{hipPos.x + 15.f * dir * scale, hipPos.y - 14.f * scale};
		const float drawPull = isShooting ? (1.f - progress) * 8.f * scale : 0.f;

		sf::RectangleShape limbTop({3.5f * scale, 18.f * scale});
		limbTop.setOrigin({1.75f * scale, 18.f * scale});
		limbTop.setPosition(bowHand);
		limbTop.setRotation(sf::degrees(-22.f * dir));
		limbTop.setFillColor(applyTint(bow.bladeColor));
		window.draw(limbTop);

		sf::RectangleShape limbBot({3.5f * scale, 18.f * scale});
		limbBot.setOrigin({1.75f * scale, 0.f});
		limbBot.setPosition(bowHand);
		limbBot.setRotation(sf::degrees(22.f * dir));
		limbBot.setFillColor(applyTint(bow.bladeColor));
		window.draw(limbBot);

		// Bowstring pulled back when shooting
		const sf::Vector2f topTip = bowHand + sf::Vector2f(std::sin(22.f * 0.01745f) * 18.f * -dir * scale, -16.5f * scale);
		const sf::Vector2f botTip = bowHand + sf::Vector2f(std::sin(22.f * 0.01745f) * 18.f * -dir * scale, 16.5f * scale);
		const sf::Vector2f nockPos = bowHand + sf::Vector2f((-7.f * scale - drawPull) * dir, 0.f);
		sf::VertexArray bowString(sf::PrimitiveType::LineStrip, 3);
		bowString[0] = {topTip, applyTint({220, 238, 242, 220})};
		bowString[1] = {nockPos, applyTint(bow.glowColor)};
		bowString[2] = {botTip, applyTint({220, 238, 242, 220})};
		window.draw(bowString);

		// Nocked glowing arrow while firing
		if (isShooting && !isMeleeSweep)
		{
			sf::RectangleShape arrow({24.f * scale, 2.2f * scale});
			arrow.setOrigin({0.f, 1.1f * scale});
			arrow.setPosition(nockPos);
			arrow.setScale({dir, 1.f});
			arrow.setFillColor(applyTint(bow.glowColor));
			window.draw(arrow);
		}
		// Quick kunai melee crescent when using secondary close-range dagger sweep
		if (isMeleeSweep)
		{
			drawGlow(window, bowHand + sf::Vector2f(14.f * dir * scale, 0.f), 26.f * scale,
				{skin.trail.r, skin.trail.g, skin.trail.b, 110});
		}
	}

	void AssetManager::loadPrincessPlayerSheets()
	{
		if (!loadPrincessPlayerSource()) return;
		bool all = true;
		for (std::size_t s = 0; s < Skins.size(); ++s) all = loadPrincessPlayerSkin(s) && all;
		princessPlayerLoaded = all;
	}

	bool AssetManager::loadPrincessPlayerSource()
	{
		const std::array<const char*, 4> paths{{
			"assets\\princess_player_sheet.png",
			"Ninja Lirux 1.0\\assets\\princess_player_sheet.png",
			"..\\..\\Ninja Lirux 1.0\\assets\\princess_player_sheet.png",
			"..\\assets\\princess_player_sheet.png"
		}};

		princessPlayerSourceReady = false;
		for (const char* path : paths)
		{
			if (!princessPlayerSource.loadFromFile(path)) continue;
			const sf::Vector2u size = princessPlayerSource.getSize();
			if (size.x < 900 || size.y < 2000)
			{
				std::cerr << "Princess player sheet smaller than 900x2000.\n";
				return false;
			}
			princessPlayerSourceReady = true;
			return true;
		}

		std::cerr << "Unable to load princess_player_sheet.png; using fallback princess.\n";
		return false;
	}

	bool AssetManager::loadPrincessPlayerSkin(std::size_t skinIndex)
	{
		if (!princessPlayerSourceReady || skinIndex >= Skins.size()) return false;
		std::unique_ptr<sf::Texture> texture = std::make_unique<sf::Texture>();
		if (!texture->loadFromImage(recolorPrincessToSkin(princessPlayerSource, Skins[skinIndex]))) return false;
		texture->setSmooth(false);
		princessPlayerTextures[skinIndex] = std::move(texture);
		return true;
	}

	namespace
	{
		// Rows of assets/princess_player_sheet.png (168x168 cells, feet on y=164).
		std::pair<int, int> resolvePrincessCell(NinjaAnimState state, float stateTime, float stateDuration)
		{
			const float progress = stateDuration > 0.f ? std::clamp(stateTime / stateDuration, 0.f, 0.999f) : 0.f;
			switch (state)
			{
			case NinjaAnimState::Idle:   return {0, static_cast<int>(stateTime * 6.f) % 4};
			case NinjaAnimState::Run:    return {1, static_cast<int>(stateTime * 13.f) % 5};
			case NinjaAnimState::Jump:   return {3, std::clamp(static_cast<int>(stateTime * 9.f), 0, 4)};
			case NinjaAnimState::Fall:   return {4, static_cast<int>(stateTime * 8.f) % 5};
			case NinjaAnimState::Slash1: return {5, std::clamp(static_cast<int>(progress * 3.f), 0, 2)};
			case NinjaAnimState::Slash2: return {5, std::clamp(2 + static_cast<int>(progress * 3.f), 0, 5)};
			case NinjaAnimState::Slash3: return {5, std::clamp(3 + static_cast<int>(progress * 3.f), 0, 5)};
			case NinjaAnimState::Dash:   return {7, std::clamp(static_cast<int>(progress * 5.f), 0, 4)};
			case NinjaAnimState::Guard:  return {11, std::clamp(static_cast<int>(stateTime * 8.f), 0, 2)};
			case NinjaAnimState::Hurt:   return {8, static_cast<int>(stateTime * 10.f) % 6};
			case NinjaAnimState::Death:  return {9, std::clamp(static_cast<int>(progress * 5.f), 0, 4)};
			case NinjaAnimState::Crouch: return {10, static_cast<int>(stateTime * 5.f) % 4};
			// Row 12 is her orb-casting cycle (she holds the moonfire bolt in frames
			// 2-3), and row 6 frame 3 is the royal bloom pose from the skill sheet.
			case NinjaAnimState::Throw:    return {12, std::clamp(static_cast<int>(progress * 4.f), 0, 3)};
			case NinjaAnimState::Ultimate: return {6, 3};
			}
			return {0, 0};
		}
	}

	void AssetManager::drawPrincessPlayer(sf::RenderTarget& window, sf::Vector2f feetPos, float scale,
		int skinIndex, NinjaAnimState state, float stateTime, float stateDuration,
		bool facingRight, sf::Color tint) const
	{
		const std::size_t sIdx = static_cast<std::size_t>(std::clamp(skinIndex, 0, static_cast<int>(Skins.size()) - 1));
		if (princessPlayerLoaded && princessPlayerTextures[sIdx])
		{
			const auto [row, col] = resolvePrincessCell(state, stateTime, stateDuration);
			// A clean 2:1 downsample of the 168px cells keeps her pixels even.
			constexpr float cellScale = 0.50f;
			sf::Sprite sprite(*princessPlayerTextures[sIdx]);
			sprite.setTextureRect(sf::IntRect({col * 168, row * 168}, {168, 168}));
			sprite.setOrigin({84.f, 164.f});
			sprite.setScale({(facingRight ? 1.f : -1.f) * cellScale * scale, cellScale * scale});
			const float idleBob = (state == NinjaAnimState::Idle) ? std::sin(stateTime * 3.2f) * 1.2f * scale : 0.f;
			// Snap to whole pixels so fractional sheet scales never shimmer.
			sprite.setPosition({std::round(feetPos.x), std::round(feetPos.y + idleBob)});
			sprite.setColor(tint);
			window.draw(sprite);
			return;
		}

		// Fallback keeps her playable from the static rescue artwork.
		drawPrincess(window, feetPos, 92.f * scale, false, facingRight, tint);
	}

	void AssetManager::drawNinjaAfterimage(sf::RenderWindow& window, const Afterimage& ghost, int skinIndex) const
	{
		const float alphaRatio = std::clamp(ghost.life / std::max(0.01f, ghost.maxLife), 0.f, 1.f);
		const std::uint8_t alpha = static_cast<std::uint8_t>(135.f * alphaRatio);
		if (ghost.avatar == AvatarClass::Marksman)
		{
			drawMarksmanSprite(window, ghost.position, 1.f, skinIndex, 0, NinjaAnimState::Dash, 0.05f, 0.16f,
				ghost.facingRight, {ghost.color.r, ghost.color.g, ghost.color.b, alpha});
			return;
		}

		if (ghost.avatar == AvatarClass::Princess)
		{
			drawPrincessPlayer(window, ghost.position, 1.f, skinIndex, NinjaAnimState::Dash, 0.05f, 0.16f,
				ghost.facingRight, {ghost.color.r, ghost.color.g, ghost.color.b, alpha});
			return;
		}

		const std::size_t sIdx = static_cast<std::size_t>(std::clamp(skinIndex, 0, static_cast<int>(Skins.size()) - 1));
		if (!avatarLoaded || !avatarTextures[sIdx]) return;

		sf::Sprite sprite(*avatarTextures[sIdx]);
		sprite.setTextureRect(sf::IntRect({ghost.col * 160, ghost.row * 120}, {160, 120}));
		sprite.setOrigin({78.f, ghost.crouch ? 117.f : 108.f});
		sprite.setScale({(ghost.facingRight ? 1.f : -1.f) * 0.68f, 0.68f});
		sprite.setPosition(ghost.position);
		sprite.setColor({ghost.color.r, ghost.color.g, ghost.color.b, alpha});
		window.draw(sprite, sf::RenderStates(sf::BlendAdd));
	}

	void AssetManager::drawArrowBolt(sf::RenderTarget& window, sf::Vector2f pos, float angleDeg, float scale,
		int skinIndex, sf::Color tint) const
	{
		const std::size_t sIdx = static_cast<std::size_t>(std::clamp(skinIndex, 0, static_cast<int>(Skins.size()) - 1));
		if (!arrowSpriteLoaded || !arrowTextures[sIdx]) return;
		const sf::Vector2u size = arrowTextures[sIdx]->getSize();
		const float s = 0.34f * scale;
		sf::Sprite bolt(*arrowTextures[sIdx]);
		bolt.setOrigin({static_cast<float>(size.x) * 0.5f, static_cast<float>(size.y) * 0.5f});
		bolt.setScale({s, s});
		bolt.setPosition(pos);
		bolt.setRotation(sf::degrees(angleDeg));
		bolt.setColor(tint);
		window.draw(bolt);
	}

	void AssetManager::drawCoin(sf::RenderTarget& window, sf::Vector2f center, float size, float timeSec) const
	{
		if (coinLoaded)
		{
			constexpr int frameCount = 8;
			constexpr int frameWidth = 176;
			constexpr int frameHeight = 184;
			constexpr int firstFrameX = 64;
			constexpr int frameStepX = 178;
			const int frame = static_cast<int>(timeSec * 12.f) % frameCount;
			sf::Sprite coin(coinTexture);
			coin.setTextureRect(sf::IntRect({firstFrameX + frame * frameStepX, 104}, {frameWidth, frameHeight}));
			coin.setOrigin({frameWidth * 0.5f, frameHeight * 0.5f});
			coin.setScale({size / static_cast<float>(frameWidth), size / static_cast<float>(frameHeight)});
			coin.setPosition(center);
			window.draw(coin);
			return;
		}

		sf::CircleShape fallback(size * 0.42f, 12);
		fallback.setOrigin({size * 0.42f, size * 0.42f});
		fallback.setPosition(center);
		fallback.setFillColor({44, 228, 220});
		fallback.setOutlineThickness(2.f);
		fallback.setOutlineColor({174, 255, 247});
		window.draw(fallback);
	}

	void AssetManager::drawCoinCollect(sf::RenderTarget& window, sf::Vector2f center, float size, float progress) const
	{
		if (!coinLoaded) return;
		constexpr int frameCount = 8;
		constexpr int frameWidth = 176;
		constexpr int frameHeight = 205;
		constexpr int firstFrameX = 64;
		constexpr int frameStepX = 178;
		const int frame = std::clamp(static_cast<int>(progress * frameCount), 0, frameCount - 1);
		sf::Sprite coin(coinTexture);
		coin.setTextureRect(sf::IntRect({firstFrameX + frame * frameStepX, 390}, {frameWidth, frameHeight}));
		coin.setOrigin({frameWidth * 0.5f, frameHeight * 0.5f});
		const float scale = (size * 1.25f) / static_cast<float>(frameWidth);
		coin.setScale({scale, scale});
		coin.setPosition(center);
		window.draw(coin);
	}

	void AssetManager::drawFloatingPlatform(sf::RenderTarget& window, const Platform& platform) const
	{
		if (!platformLoaded)
		{
			drawRect(window, platform.bounds.position, platform.bounds.size, {37, 49, 54});
			drawRect(window, platform.bounds.position, {platform.bounds.size.x, 5.f}, {112, 160, 143});
			return;
		}

		// assets/Moonlit Ninja Deck.png is 1400x260 with the plank surface on row 0.
		// Each ledge shows a 700 px slice of the deck so the grain keeps its shape
		// instead of being stretched across the whole platform width.
		constexpr int sliceWidth = 700;
		constexpr int sliceHeight = 108;
		const sf::Vector2u size = platformTexture.getSize();
		const int maxOffset = std::max(0, static_cast<int>(size.x) - sliceWidth);
		const int offset = maxOffset > 0
			? static_cast<int>(std::abs(platform.bounds.position.x)) % maxOffset
			: 0;
		const float deckScale = platform.bounds.size.x / static_cast<float>(sliceWidth);

		sf::Sprite floatingPlatform(platformTexture);
		floatingPlatform.setTextureRect(sf::IntRect({offset, 0}, {sliceWidth, sliceHeight}));
		floatingPlatform.setScale({deckScale, deckScale});
		floatingPlatform.setPosition(platform.bounds.position);
		floatingPlatform.setColor(platform.tint);
		window.draw(floatingPlatform);

		if (platform.moving)
		{
			drawGlow(window, {platform.bounds.position.x + 14.f, platform.bounds.position.y + platform.bounds.size.y + 3.f}, 6.f, {120, 235, 255, 80});
			drawGlow(window, {platform.bounds.position.x + platform.bounds.size.x - 14.f, platform.bounds.position.y + platform.bounds.size.y + 3.f}, 6.f, {120, 235, 255, 80});
		}
	}

	void AssetManager::drawDeckGround(sf::RenderTarget& window, const sf::FloatRect& bounds) const
	{
		if (!platformLoaded)
		{
			drawRect(window, bounds.position, bounds.size, {37, 49, 54});
			drawRect(window, bounds.position, {bounds.size.x, 5.f}, {112, 160, 143});
			return;
		}

		// Tile the ninja walkway along the ground run, mirroring every other tile so
		// the planks, rope-wrapped posts and clan banners flow without a visible seam.
		const sf::Vector2u size = platformTexture.getSize();
		const float deckScale = bounds.size.y / static_cast<float>(size.y);
		const float tileWidth = static_cast<float>(size.x) * deckScale;
		if (tileWidth <= 1.f) return;

		const float right = bounds.position.x + bounds.size.x;
		int tile = 0;
		for (float x = bounds.position.x; x < right - 0.5f; x += tileWidth, ++tile)
		{
			const float width = std::min(tileWidth, right - x);
			const int sourceWidth = std::clamp(static_cast<int>(std::round(width / deckScale)), 1,
				static_cast<int>(size.x));
			const bool mirrored = (tile % 2) == 1;

			sf::Sprite deck(platformTexture);
			deck.setTextureRect(sf::IntRect({mirrored ? static_cast<int>(size.x) - sourceWidth : 0, 0},
				{sourceWidth, static_cast<int>(size.y)}));
			deck.setScale({mirrored ? -deckScale : deckScale, deckScale});
			deck.setPosition({mirrored ? x + width : x, bounds.position.y});
			window.draw(deck);
		}
	}

	void AssetManager::drawArtSprite(sf::RenderTarget& target, ArtSprite sprite, sf::Vector2f anchor, float width,
		ArtAnchor mode, float rotationDeg, bool flipX, sf::Color tint) const
	{
		const ArtRect& art = ArtRects[static_cast<std::size_t>(sprite)];
		if (width <= 0.01f) return;
		const float scale = width / static_cast<float>(art.w);
		const float originY = (mode == ArtAnchor::Bottom) ? static_cast<float>(art.h)
			: (mode == ArtAnchor::Top ? 0.f : static_cast<float>(art.h) * 0.5f);

		sf::Sprite picture(trapAtlas);
		picture.setTextureRect(sf::IntRect({art.x, art.y}, {art.w, art.h}));
		picture.setOrigin({static_cast<float>(art.w) * 0.5f, originY});
		picture.setScale({flipX ? -scale : scale, scale});
		picture.setPosition(anchor);
		picture.setRotation(sf::degrees(rotationDeg));
		picture.setColor(tint);
		target.draw(picture);
	}

	void AssetManager::drawHazard(sf::RenderTarget& target, const Hazard& hazard, float timeSec, int tier) const
	{
		const sf::FloatRect& b = hazard.bounds;
		const sf::Vector2f center{b.position.x + b.size.x * 0.5f, b.position.y + b.size.y * 0.5f};
		const float bottom = b.position.y + b.size.y;

		if (!trapAtlasLoaded)
		{
			drawRect(target, b.position, b.size, {196, 74, 74, 225});
			return;
		}

		// Hot warning line on the floor so traps never read as scenery.
		if (hazard.type == HazardType::Spikes || hazard.type == HazardType::Saw || hazard.type == HazardType::Flame)
		{
			const float pulse = 0.62f + 0.38f * std::sin(timeSec * 3.2f + hazard.phase);
			drawRect(target, {b.position.x - 2.f, bottom + 1.f}, {b.size.x + 4.f, 2.2f},
				hazard.spectral ? sf::Color(146, 92, 255, static_cast<std::uint8_t>(92.f * pulse))
				: sf::Color(255, 72, 72, static_cast<std::uint8_t>(86.f * pulse)));
		}

		switch (hazard.type)
		{
		case HazardType::Spikes:
		{
			const float pulse = 0.7f + 0.3f * std::sin(timeSec * 3.6f + hazard.phase);
			const sf::Color warn = hazard.spectral ? sf::Color(150, 92, 255, static_cast<std::uint8_t>(52.f * pulse))
				: sf::Color(255, 84, 84, static_cast<std::uint8_t>(46.f * pulse));
			drawSoftGlow(target, {center.x, bottom - 5.f}, b.size.x * 0.58f, warn);
			drawArtSprite(target, hazard.spectral ? ArtSprite::VoidSpikes : ArtSprite::SpikeStrip,
				{center.x, bottom + 3.f}, b.size.x * 1.4f, ArtAnchor::Bottom);
			break;
		}

		case HazardType::Saw:
		{
			// The blade art keeps its wooden frame, so the motion reads through a
			// grinding glow, flying sparks and the whole rig sliding along the floor.
			const float pulse = 0.8f + 0.2f * std::sin(timeSec * 9.f + hazard.phase);
			const sf::Vector2f hub{center.x, bottom - b.size.x * 0.7f};
			drawSoftGlow(target, hub, 27.f * pulse, sf::Color(255, 96, 70, 88));

			drawArtSprite(target, ArtSprite::Saw, {center.x, bottom + 2.f}, b.size.x * 1.5f, ArtAnchor::Bottom);

			// Grinding sparks kicked off the teeth, drawn in front of the blade.
			for (int i = 0; i < 9; ++i)
			{
				const float seed = static_cast<float>(i) * 1.7f + hazard.phase;
				const float life = std::fmod(timeSec * (1.6f + i * 0.19f) + seed * 0.7f, 1.f);
				const float ang = seed * 2.4f + timeSec * 2.6f;
				const float radius = b.size.x * (0.42f + life * 0.2f);
				sf::RectangleShape spark({3.4f * (1.f - life * 0.5f), 1.5f});
				spark.setOrigin({1.7f, 0.75f});
				spark.setPosition({hub.x + std::cos(ang) * radius,
					hub.y + std::sin(ang) * radius * 0.9f - life * 10.f});
				spark.setRotation(sf::degrees(ang * 57.2958f));
				spark.setFillColor({255, 220, 160, static_cast<std::uint8_t>(235.f * (1.f - life * 0.85f))});
				target.draw(spark, sf::RenderStates(sf::BlendAdd));
			}
			break;
		}

		case HazardType::Flame:
		{
			const float flicker = 0.88f + 0.1f * std::sin(timeSec * 11.f + hazard.phase)
				+ 0.04f * std::sin(timeSec * 23.f + hazard.phase * 2.f);
			const float artW = b.size.x * 1.5f;
			const float artH = artW * 138.f / 125.f;
			const sf::Vector2f bowl{center.x, bottom - artH * 0.34f};

			const sf::Color flameColor = hazard.spectral ? sf::Color(178, 104, 255, 225) : sf::Color(255, 128, 54, 225);
			const sf::Color coreColor = hazard.spectral ? sf::Color(236, 206, 255, 235) : sf::Color(255, 226, 142, 235);

			drawSoftGlow(target, bowl, 31.f * flicker,
				hazard.spectral ? sf::Color(150, 90, 255, 84) : sf::Color(255, 110, 45, 76));

			drawArtSprite(target, hazard.spectral ? ArtSprite::VoidBrazier : ArtSprite::Brazier,
				{center.x, bottom + 3.f}, artW, ArtAnchor::Bottom);

			// The sheet art already carries the fire; the core only breathes with the
			// flicker and throws embers, which keeps the silhouette exact.
			sf::CircleShape core(9.5f * flicker, 12);
			core.setOrigin({9.5f * flicker, 9.5f * flicker});
			core.setPosition({bowl.x, bowl.y + 1.f});
			core.setFillColor({coreColor.r, coreColor.g, coreColor.b, 26});
			target.draw(core, sf::RenderStates(sf::BlendAdd));

			for (int i = 0; i < 5; ++i)
			{
				const float seed = static_cast<float>(i) * 2.3f + hazard.phase;
				const float rise = std::fmod(timeSec * (20.f + i * 7.f) + seed * 26.f, 48.f);
				sf::CircleShape ember(1.6f, 4);
				ember.setPosition({bowl.x + std::sin(timeSec * 2.7f + seed) * (6.f + i * 2.2f),
					bowl.y - 8.f - rise});
				ember.setFillColor({flameColor.r, flameColor.g, flameColor.b,
					static_cast<std::uint8_t>(205.f * (1.f - rise / 48.f))});
				target.draw(ember, sf::RenderStates(sf::BlendAdd));
			}
			break;
		}

		case HazardType::CeilingSpikes:
		{
			const float sway = std::sin(timeSec * 2.3f + hazard.phase) * 3.4f;
			const float glint = 0.5f + 0.5f * std::sin(timeSec * 4.2f + hazard.phase);
			drawSoftGlow(target, {center.x, b.position.y + b.size.y * 0.74f}, 27.f,
				{255, 118, 108, static_cast<std::uint8_t>(30.f * glint)});
			drawArtSprite(target, ArtSprite::HangingSpikes, {center.x, b.position.y}, b.size.x, ArtAnchor::Top,
				sway);
			break;
		}

		case HazardType::SwingingMace:
		{
			const sf::Vector2f pivot{hazard.pivotX, hazard.pivotY};
			const sf::Vector2f head{center.x, center.y};
			const sf::Vector2f delta{head.x - pivot.x, head.y - pivot.y};
			const float length = std::sqrt(delta.x * delta.x + delta.y * delta.y);

			drawRect(target, {pivot.x - 21.f, pivot.y - 5.f}, {42.f, 9.f}, {40, 27, 27});
			drawRect(target, {pivot.x - 24.f, pivot.y - 7.f}, {48.f, 3.f}, {104, 68, 54});

			const int links = std::max(4, static_cast<int>(length / 9.f));
			for (int i = 0; i < links; ++i)
			{
				const float f = (static_cast<float>(i) + 0.5f) / static_cast<float>(links);
				const float radius = (i % 2 == 0) ? 3.8f : 2.7f;
				sf::CircleShape link(radius);
				link.setOrigin({radius, radius});
				link.setPosition({pivot.x + delta.x * f, pivot.y + delta.y * f});
				link.setFillColor(i % 2 == 0 ? sf::Color(104, 80, 68) : sf::Color(74, 56, 50));
				link.setOutlineThickness(1.f);
				link.setOutlineColor({30, 20, 22});
				target.draw(link);
			}

			// Two fading ghosts behind the ball sell the swing speed.
			for (int i = 2; i >= 1; --i)
			{
				const float lag = 0.045f * static_cast<float>(i);
				const float trailAngle = std::sin((timeSec - lag) * 1.5f + hazard.phase) * 1.12f;
				const sf::Vector2f trailHead{pivot.x + std::sin(trailAngle) * length,
					pivot.y + std::cos(trailAngle) * length};
				drawArtSprite(target, ArtSprite::MaceBall, trailHead, b.size.x * (0.96f + i * 0.02f), ArtAnchor::Center,
					0.f, false, {255, 226, 226, static_cast<std::uint8_t>(26.f + 16.f * (2 - i))});
			}

			const float glowPulse = 0.75f + 0.25f * std::sin(timeSec * 8.f + hazard.phase);
			drawSoftGlow(target, head, 26.f * glowPulse, {255, 76, 76, 78});
			drawArtSprite(target, ArtSprite::MaceBall, head, b.size.x, ArtAnchor::Center);
			break;
		}

		case HazardType::ArrowTrap:
		{
			const float artW = b.size.x * 1.05f;
			const float artH = artW * 88.f / 90.f;
			const float dir = hazard.facingRight ? 1.f : -1.f;
			const sf::Vector2f muzzle{center.x + dir * artW * 0.44f, bottom - artH * 0.55f};

			if (hazard.timer > 0.f && hazard.timer < 0.7f)
			{
				const float charge = 1.f - hazard.timer / 0.7f;
				drawSoftGlow(target, muzzle, 19.f + charge * 9.f,
					{255, 66, 58, static_cast<std::uint8_t>(52.f + 78.f * charge)});
			}

			drawArtSprite(target, ArtSprite::ArrowBox, {center.x, bottom + 2.f}, artW,
				ArtAnchor::Bottom, 0.f, !hazard.facingRight);

			// Loaded bolt waiting in the slot while the trap reloads.
			if (hazard.timer > 0.55f)
			{
				const sf::Vector2f tip{muzzle.x + dir * 13.f, muzzle.y};
				sf::RectangleShape shaft({11.f, 2.6f});
				shaft.setOrigin({dir > 0.f ? 0.f : 11.f, 1.3f});
				shaft.setPosition({muzzle.x, muzzle.y});
				shaft.setFillColor({255, 216, 150, 235});
				target.draw(shaft);

				sf::ConvexShape head(3);
				head.setPoint(0, tip);
				head.setPoint(1, {tip.x - dir * 7.f, tip.y - 4.2f});
				head.setPoint(2, {tip.x - dir * 7.f, tip.y + 4.2f});
				head.setFillColor({255, 238, 194, 240});
				target.draw(head);
			}
			break;
		}
		}
	}

	void AssetManager::drawProp(sf::RenderTarget& target, const Prop& prop, float timeSec) const
	{
		if (!trapAtlasLoaded) return;

		const float wobble = std::sin(timeSec * 1.7f + prop.position.x * 0.013f) * 0.8f;
		const float flicker = 0.84f + 0.16f * std::sin(timeSec * 6.4f + prop.position.x * 0.05f)
			+ 0.05f * std::sin(timeSec * 15.3f + prop.position.x);

		ArtSprite sprite = ArtSprite::Crate;
		float width = 50.f;
		sf::Color tint = sf::Color::White;
		switch (prop.type)
		{
		case PropType::Crate:        sprite = ArtSprite::Crate;        width = 58.f;  break;
		case PropType::TallCrate:    sprite = ArtSprite::TallCrate;    width = 60.f;  break;
		case PropType::CrateBanner:  sprite = ArtSprite::CrateBanner;  width = 64.f;  break;
		case PropType::Barrel:       sprite = ArtSprite::Barrel;       width = 54.f;  break;
		case PropType::Pot:          sprite = ArtSprite::Pot;          width = 52.f;  break;
		case PropType::SpikedFence:  sprite = ArtSprite::SpikedFence;  width = 90.f;  break;
		case PropType::BannerPost:   sprite = ArtSprite::BannerPost;   width = 56.f;  break;
		case PropType::LanternTower: sprite = ArtSprite::LanternTower; width = 78.f;  break;
		case PropType::CherryTree:
			sprite = ArtSprite::CherryTree;
			width = 170.f;
			tint = {208, 198, 224};
			break;
		case PropType::StoneLantern: sprite = ArtSprite::StoneLantern; width = 48.f;  break;
		}

		drawArtSprite(target, sprite, prop.position, width, ArtAnchor::Bottom, wobble, false, tint);

		if (prop.type == PropType::LanternTower)
		{
			drawSoftGlow(target, {prop.position.x, prop.position.y - 78.f}, 30.f * flicker, {255, 172, 84, 78});
			drawSoftGlow(target, {prop.position.x, prop.position.y - 8.f}, 46.f, {255, 150, 74, 34});
		}
		else if (prop.type == PropType::StoneLantern)
		{
			drawSoftGlow(target, {prop.position.x, prop.position.y - 50.f}, 21.f * flicker, {255, 172, 84, 70});
			drawSoftGlow(target, {prop.position.x, prop.position.y - 6.f}, 30.f, {255, 152, 76, 28});
		}
	}

	void AssetManager::drawSwordFlourish(sf::RenderWindow& window, sf::Vector2f handPos, bool facingRight,
		float swordAngleDeg, const WeaponDef& katana, float alphaScale) const
	{
		if (!swordLoaded || alphaScale <= 0.02f) return;
		const float facingSign = facingRight ? 1.f : -1.f;
		sf::Sprite sword(swordTexture);
		sword.setOrigin({660.f, 75.f});
		sword.setScale({-facingSign * 0.125f, 0.125f});
		sword.setColor({katana.bladeColor.r, katana.bladeColor.g, katana.bladeColor.b, static_cast<std::uint8_t>(235.f * alphaScale)});
		sword.setPosition(handPos);
		sword.setRotation(sf::degrees(facingSign * swordAngleDeg));
		window.draw(sword);
	}

	void AssetManager::drawEnemySprite(sf::RenderTarget& window, const Enemy& enemy, bool facingRight,
		float pulseTime) const
	{
		const sf::Texture* texture = enemy.boss ? &bossTexture : &minionTexture;
		const bool loaded = enemy.boss ? bossLoaded : minionLoaded;
		const sf::Vector2f hitboxSize = enemy.boss ? sf::Vector2f(68.f, 88.f)
			: (enemy.type == EnemyType::ShadowBrute ? sf::Vector2f(52.f, 64.f) : sf::Vector2f(42.f, 54.f));

		sf::Color tint = sf::Color::White;
		if (enemy.hitFlash > 0.f)
		{
			tint = {255, 255, 255, 255};
		}
		else if (enemy.stunTimer > 0.f)
		{
			tint = {255, 224, 130, 255};
		}
		else if (enemy.chillTimer > 0.f)
		{
			tint = {135, 215, 255, 255};
		}
		else
		{
			switch (enemy.type)
			{
			case EnemyType::Ronin: tint = {255, 240, 240, 255}; break;
			case EnemyType::ShurikenAcolyte: tint = {165, 210, 255, 255}; break;
			case EnemyType::ShadowBrute: tint = {255, 145, 130, 255}; break;
			case EnemyType::BossOni: tint = {255, 210, 195, 255}; break;
			case EnemyType::BossKunoichi: tint = {230, 170, 255, 255}; break;
			case EnemyType::BossShogun: tint = {255, 150, 150, 255}; break;
			case EnemyType::SkeletonBat: tint = {248, 232, 255, 255}; break;
			}
		}

		if (enemy.type == EnemyType::SkeletonBat && batLoaded)
		{
			constexpr float cellW = 192.f;
			constexpr float cellH = 208.f;
			int row = 0;
			int col = 0;
			if (enemy.health <= 0.f && enemy.deathTimer > 0.f)
			{
				row = 4; // DIE
				col = std::clamp(static_cast<int>((1.f - enemy.deathTimer / 0.62f) * 5.f), 0, 4);
			}
			else if (enemy.hitFlash > 0.f)
			{
				row = 3; // HURT
				col = static_cast<int>(pulseTime * 16.f) % 2;
			}
			else if (enemy.meleeWinding || enemy.diveTimer > 0.f)
			{
				row = 2; // ATTACK (BITE)
				const float progress = enemy.meleeWinding
					? std::clamp(1.f - enemy.telegraphTimer / 0.42f, 0.f, 0.999f) * 0.34f
					: std::clamp(1.f - enemy.diveTimer / 0.42f, 0.f, 1.f);
				col = std::clamp(static_cast<int>(progress * 5.f), 0, 4);
			}
			else if (std::abs(enemy.velocity.x) > 24.f || std::abs(enemy.velocity.y) > 40.f)
			{
				row = 1; // FLY (MOVE)
				col = static_cast<int>(enemy.animTimer * 12.f) % 4;
			}
			else
			{
				row = 0; // IDLE (FLYING)
				col = static_cast<int>(enemy.animTimer * 7.f) % 4;
			}

			sf::Sprite sprite(batTexture);
			sprite.setTextureRect(sf::IntRect({col * 192, row * 208}, {192, 208}));
			sprite.setOrigin({cellW * 0.5f, cellH * 0.5f});
			constexpr float batScale = 0.44f;
			sprite.setScale({facingRight ? batScale : -batScale, batScale});
			sprite.setPosition({enemy.position.x + hitboxSize.x * 0.5f, enemy.position.y + hitboxSize.y * 0.5f});
			sprite.setColor(tint);
			window.draw(sprite);

			if (enemy.hitFlash > 0.f)
			{
				sf::Sprite flashSprite = sprite;
				const std::uint8_t a = static_cast<std::uint8_t>(std::clamp(enemy.hitFlash * 850.f, 0.f, 200.f));
				flashSprite.setColor({255, 255, 255, a});
				window.draw(flashSprite, sf::RenderStates(sf::BlendAdd));
			}
			return;
		}

		const float walkBob = std::abs(enemy.velocity.x) > 10.f
			? std::abs(std::sin(enemy.animTimer * 10.f)) * -4.f
			: std::sin(pulseTime * 3.f) * 1.5f;

		if (loaded)
		{
			const sf::Vector2u textureSize = texture->getSize();
			sf::Vector2f maxSize = enemy.boss ? sf::Vector2f(96.f, 106.f) : sf::Vector2f(52.f, 66.f);
			if (enemy.type == EnemyType::ShadowBrute) maxSize = {64.f, 80.f};

			const float spriteScale = std::min(maxSize.x / static_cast<float>(textureSize.x),
				maxSize.y / static_cast<float>(textureSize.y));
			sf::Sprite sprite(*texture);
			sprite.setOrigin({static_cast<float>(textureSize.x) * 0.5f, static_cast<float>(textureSize.y)});
			sprite.setScale({facingRight ? spriteScale : -spriteScale, spriteScale});
			sprite.setPosition({enemy.position.x + hitboxSize.x * 0.5f, enemy.position.y + hitboxSize.y + walkBob});
			if (enemy.meleeWinding || enemy.bossAction == BossAction::TelegraphDash || enemy.bossAction == BossAction::TelegraphLeap)
			{
				sprite.setRotation(sf::degrees(facingRight ? -8.f : 8.f));
			}
			sprite.setColor(tint);
			window.draw(sprite);

			if (enemy.hitFlash > 0.f)
			{
				sf::Sprite flashSprite = sprite;
				const std::uint8_t a = static_cast<std::uint8_t>(std::clamp(enemy.hitFlash * 850.f, 0.f, 200.f));
				flashSprite.setColor({255, 255, 255, a});
				window.draw(flashSprite, sf::RenderStates(sf::BlendAdd));
			}
			return;
		}

		const sf::Color body = enemy.hitFlash > 0.f ? sf::Color::White : sf::Color(86, 44, 54);
		drawRect(window, {enemy.position.x + 7.f, enemy.position.y + 18.f + walkBob},
			{hitboxSize.x - 14.f, hitboxSize.y - 22.f}, body);
		drawRect(window, {enemy.position.x, enemy.position.y + walkBob}, {hitboxSize.x, 22.f}, body);
	}
}
