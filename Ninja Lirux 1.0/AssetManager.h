#pragma once

#include "GameTypes.h"
#include <SFML/Graphics.hpp>
#include <array>
#include <memory>

namespace ninja_lirux
{
	enum class NinjaAnimState
	{
		Idle,
		Run,
		Jump,
		Fall,
		Slash1,
		Slash2,
		Slash3,
		Dash,
		Guard,
		Hurt,
		Death,
		Crouch,
		Throw,
		Ultimate
	};

	// Sprites packed into assets/Ninja Trap Atlas.png (see ArtRects in the .cpp).
	enum class ArtSprite
	{
		SpikeStrip, VoidSpikes, FireStrip, HangingSpikes, Saw, Mace, MaceBall,
		Brazier, VoidBrazier, ArrowBox,
		Crate, TallCrate, CrateBanner, Barrel, Pot,
		SpikedFence, BannerPost, LanternTower, CherryTree, StoneLantern
	};

	enum class ArtAnchor { Bottom, Center, Top };

	class AssetManager
	{
	public:
		bool loadAll();

		// Staged loading for the opening screen: every call performs one real
		// asset job (texture upload or palette recolour) so the bar tracks work.
		void beginLoading();
		bool loadNextStage();
		float loadingProgress() const
		{
			return loadTotalWeight > 0.f ? std::clamp(loadDoneWeight / loadTotalWeight, 0.f, 1.f) : 1.f;
		}
		int loadingStageIndex() const { return loadCursor - 1; }
		int loadingStageCount() const { return loadStageCount; }
		const char* loadingStageLabel(int index) const;

		const sf::Texture& titleArtTexture() const { return titleArt; }
		bool hasTitleArt() const { return titleArtLoaded; }

		void drawAvatar(sf::RenderTarget& window, AvatarClass avatar, sf::Vector2f feetPos, float scale,
			int skinIndex, int katanaIndex, int bowIndex, NinjaAnimState state, float stateTime,
			float stateDuration, bool facingRight, sf::Color tint = sf::Color::White) const;

		void drawNinjaSprite(sf::RenderTarget& window, sf::Vector2f feetPos, float scale,
			int skinIndex, NinjaAnimState state, float stateTime, float stateDuration,
			bool facingRight, sf::Color tint = sf::Color::White) const;

		void drawMarksmanSprite(sf::RenderTarget& window, sf::Vector2f feetPos, float scale,
			int skinIndex, int bowIndex, NinjaAnimState state, float stateTime, float stateDuration,
			bool facingRight, sf::Color tint = sf::Color::White) const;

		// Moon princess player sheet (assets/princess_player_sheet.png), one row per state.
		void drawPrincessPlayer(sf::RenderTarget& window, sf::Vector2f feetPos, float scale,
			int skinIndex, NinjaAnimState state, float stateTime, float stateDuration,
			bool facingRight, sf::Color tint = sf::Color::White) const;

		void drawNinjaAfterimage(sf::RenderWindow& window, const Afterimage& ghost, int skinIndex) const;

		void drawArrowBolt(sf::RenderTarget& window, sf::Vector2f pos, float angleDeg, float scale,
			int skinIndex, sf::Color tint = sf::Color::White) const;

		void drawCoin(sf::RenderTarget& window, sf::Vector2f center, float size, float timeSec) const;
		void drawCoinCollect(sf::RenderTarget& window, sf::Vector2f center, float size, float progress) const;

		void drawFloatingPlatform(sf::RenderTarget& window, const Platform& platform) const;
		void drawDeckGround(sf::RenderTarget& window, const sf::FloatRect& bounds) const;

		void drawHazard(sf::RenderTarget& target, const Hazard& hazard, float timeSec, int tier) const;
		void drawProp(sf::RenderTarget& target, const Prop& prop, float timeSec) const;

		// Moon princess artwork cut from assets/Princess Rescue Pixel Art Sheet.png.
		bool hasPrincessArt() const { return princessIdleLoaded && princessRescuedLoaded; }
		void drawPrincess(sf::RenderTarget& target, sf::Vector2f feetPos, float heightPx, bool rescued,
			bool facingRight = true, sf::Color tint = sf::Color::White) const;
		void drawPrincessPortrait(sf::RenderTarget& target, sf::Vector2f centerBottom, float heightPx,
			sf::Color tint = sf::Color::White) const;
		void drawTorch(sf::RenderTarget& target, sf::Vector2f basePos, float timeSec) const;

		const sf::Texture& endingArtTexture() const { return endingArt; }
		bool hasEndingArt() const { return endingArtLoaded; }

		bool hasTrapAtlas() const { return trapAtlasLoaded; }
		void drawSwordFlourish(sf::RenderWindow& window, sf::Vector2f handPos, bool facingRight,
			float swordAngleDeg, const WeaponDef& katana, float alphaScale) const;

		void drawEnemySprite(sf::RenderTarget& window, const Enemy& enemy, bool facingRight,
			float pulseTime) const;

		bool hasAvatarSprites() const { return avatarLoaded; }
		bool hasArcherSprites() const { return archerLoaded; }
		bool hasPrincessPlayerArt() const { return princessPlayerLoaded; }
		bool hasArrowSprite() const { return arrowSpriteLoaded; }
		bool hasPlatformTexture() const { return platformLoaded; }
		bool hasBatSprites() const { return batLoaded; }
		bool hasSwordTexture() const { return swordLoaded; }

	private:
		bool loadTextureFromCandidates(sf::Texture& texture, const std::array<const char*, 4>& paths, bool smooth = false);
		void loadAvatarSheets();
		void loadArcherSheets();
		bool loadAvatarSource();
		bool loadAvatarSkin(std::size_t skinIndex);
		bool loadArcherSources();
		bool loadArcherSkin(std::size_t skinIndex);
		void loadPrincessPlayerSheets();
		bool loadPrincessPlayerSource();
		bool loadPrincessPlayerSkin(std::size_t skinIndex);
		void drawArtSprite(sf::RenderTarget& target, ArtSprite sprite, sf::Vector2f anchor, float width,
			ArtAnchor mode, float rotationDeg = 0.f, bool flipX = false, sf::Color tint = sf::Color::White) const;

		std::array<std::unique_ptr<sf::Texture>, 5> avatarTextures{};
		sf::Texture coinTexture;
		sf::Texture platformTexture;
		sf::Texture swordTexture;
		sf::Texture minionTexture;
		sf::Texture bossTexture;
		sf::Texture batTexture;
		std::array<std::unique_ptr<sf::Texture>, 5> archerTextures{};
		std::array<std::unique_ptr<sf::Texture>, 5> arrowTextures{};
		std::array<std::unique_ptr<sf::Texture>, 5> princessPlayerTextures{};
		sf::Image princessPlayerSource;
		bool princessPlayerSourceReady = false;
		bool princessPlayerLoaded = false;

		sf::Texture titleArt;
		bool titleArtLoaded = false;
		sf::Image avatarSource;
		bool avatarSourceReady = false;
		sf::Image archerSource;
		sf::Image arrowSource;
		bool archerSourceReady = false;
		bool arrowSourceReady = false;

		int loadCursor = 0;
		int loadStageCount = 0;
		float loadDoneWeight = 0.f;
		float loadTotalWeight = 0.f;

		bool avatarLoaded = false;
		bool coinLoaded = false;
		bool platformLoaded = false;
		bool swordLoaded = false;
		bool minionLoaded = false;
		bool bossLoaded = false;
		bool batLoaded = false;
		bool archerLoaded = false;
		bool arrowSpriteLoaded = false;
		sf::Texture trapAtlas;
		bool trapAtlasLoaded = false;
		sf::Texture princessIdle;
		sf::Texture princessRescued;
		sf::Texture princessPortrait;
		sf::Texture endingArt;
		bool princessIdleLoaded = false;
		bool princessRescuedLoaded = false;
		bool princessPortraitLoaded = false;
		bool endingArtLoaded = false;
	};
}
