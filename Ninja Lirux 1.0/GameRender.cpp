#include "Game.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace ninja_lirux
{
	namespace
	{
		std::string formatMult(float val)
		{
			std::ostringstream oss;
			oss << std::fixed << std::setprecision(2) << val << "x";
			return oss.str();
		}
	}

	void Game::render()
	{
		refreshUiView();
		window.setView(uiView);
		const DungeonTheme& theme = Themes[static_cast<std::size_t>(std::clamp(tier - 1, 0, 14))];
		window.clear(theme.skyTop);

		if (screen == Screen::Loading) { drawLoading(window); window.display(); return; }
		if (screen == Screen::Title) { drawTitle(); window.display(); return; }
		if (screen == Screen::StorySelect) { drawStorySelect(); window.display(); return; }
		if (screen == Screen::StoryIntro) { drawStoryIntro(); window.display(); return; }
		if (screen == Screen::Ending) { drawEnding(); window.display(); return; }
		if (screen == Screen::ModeSelect) { drawModeSelect(); window.display(); return; }
		if (screen == Screen::Lobby) { drawLobby(); window.display(); return; }
		if (screen == Screen::CharacterSelect) { drawCharacterSelect(); window.display(); return; }
		if (screen == Screen::Map) { drawMap(); window.display(); return; }
		if (screen == Screen::WeaponShop) { drawWeaponShop(); window.display(); return; }
		if (screen == Screen::Inventory) { drawInventory(); window.display(); return; }
		if (screen == Screen::SkinShop) { drawSkinShop(); window.display(); return; }
		if (screen == Screen::Forge) { drawForge(); window.display(); return; }
		if (screen == Screen::Settings) { drawSettings(); window.display(); return; }
		if (screen == Screen::Controls) { drawControls(); window.display(); return; }

		drawScenery();
		drawWeather();

		const float shakeMag = shakeTrauma * shakeTrauma * 14.f;
		const float t = animClock.getElapsedTime().asSeconds();
		const sf::Vector2f shakeOffset{
			std::round(std::sin(t * 73.f) * shakeMag),
			std::round(std::cos(t * 61.f) * shakeMag * 0.8f)
		};
		// Whole-pixel camera keeps the pixel art crisp while it scrolls.
		sf::View worldView(sf::FloatRect(
			{std::round(cameraX + shakeOffset.x), shakeOffset.y},
			{static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}
		));
		worldView.setViewport(uiView.getViewport());
		window.setView(worldView);

		drawLevel();
		if (screen != Screen::Victory) drawPlayer();
		drawCombatEffects();

		window.setView(uiView);
		drawHud(window);

		if (ultimateFlash > 0.f)
		{
			const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
			const auto alpha = static_cast<std::uint8_t>(std::clamp(ultimateFlash * 520.f, 0.f, 165.f));
			drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)},
				{skin.trail.r, skin.trail.g, skin.trail.b, alpha});
		}

		if (screen == Screen::GameOver) drawGameOver();
		else if (screen == Screen::LevelComplete || screen == Screen::Victory) drawLevelComplete();

		window.display();
	}

	void Game::drawScenery() const
	{
		const DungeonTheme& theme = Themes[static_cast<std::size_t>(std::clamp(tier - 1, 0, 14))];
		const float timeSec = animClock.getElapsedTime().asSeconds();

		drawGradientV(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)},
			theme.skyTop, theme.skyBottom);

		for (int i = 0; i < 34; ++i)
		{
			const float sx = std::fmod(static_cast<float>(i * 197 + 43) - cameraX * 0.02f + 2560.f, static_cast<float>(ScreenWidth));
			const float sy = 45.f + static_cast<float>((i * 89) % 230);
			const float twinkle = 0.45f + 0.55f * std::sin(timeSec * 2.1f + static_cast<float>(i));
			sf::CircleShape star(i % 4 == 0 ? 1.8f : 1.1f);
			star.setPosition({sx, sy});
			star.setFillColor({235, 244, 255, static_cast<std::uint8_t>(145.f * twinkle)});
			window.draw(star);
		}

		const sf::Vector2f moonPos{980.f - cameraX * 0.03f, 138.f};
		drawGlow(window, moonPos, 135.f, {theme.moonColor.r, theme.moonColor.g, theme.moonColor.b, 26});
		drawGlow(window, moonPos, 78.f, {theme.moonColor.r, theme.moonColor.g, theme.moonColor.b, 48});
		sf::CircleShape moon(48.f);
		moon.setOrigin({48.f, 48.f});
		moon.setPosition(moonPos);
		moon.setFillColor({theme.moonColor.r, theme.moonColor.g, theme.moonColor.b, 225});
		window.draw(moon);

		for (int layer = 0; layer < 3; ++layer)
		{
			const float parallax = (layer == 0) ? 0.09f : (layer == 1 ? 0.24f : 0.46f);
			const sf::Color shade = (layer == 0) ? theme.farShade : (layer == 1 ? theme.midShade : theme.nearShade);
			const float baseY = 470.f + static_cast<float>(layer) * 64.f;
			const float step = 220.f;
			const float offset = std::fmod(cameraX * parallax, step);

			for (int i = -1; i < 8; ++i)
			{
				const float x = static_cast<float>(i) * step - offset;
				if (layer == 0)
				{
					sf::ConvexShape peak(3);
					peak.setPoint(0, {x - 40.f, GroundY});
					peak.setPoint(1, {x + 110.f, baseY - 190.f - static_cast<float>((i + 5) % 3) * 35.f});
					peak.setPoint(2, {x + 280.f, GroundY});
					peak.setFillColor(shade);
					window.draw(peak);
				}
				else if (theme.style == SceneryStyle::Cavern)
				{
					drawRect(window, {x + 25.f, 70.f}, {56.f, 130.f + static_cast<float>((i + 4) % 3) * 40.f}, shade);
					drawRect(window, {x + 10.f, baseY - 175.f}, {128.f, 240.f}, shade);
					drawRect(window, {x + 48.f, baseY - 130.f}, {7.f, 46.f},
						{theme.groundTrim.r, theme.groundTrim.g, theme.groundTrim.b, 120});
				}
				else if (theme.style == SceneryStyle::Temple || theme.style == SceneryStyle::Citadel)
				{
					drawRect(window, {x + 44.f, baseY - 118.f}, {112.f, 145.f}, shade);
					drawRect(window, {x + 24.f, baseY - 130.f}, {152.f, 15.f}, shade);
					drawRect(window, {x + 62.f, baseY - 172.f}, {76.f, 44.f}, shade);
					drawRect(window, {x + 48.f, baseY - 182.f}, {104.f, 11.f}, shade);
					if (layer == 2)
					{
						drawRect(window, {x + 92.f, baseY - 90.f}, {16.f, 22.f},
							{theme.groundTrim.r, theme.groundTrim.g, theme.groundTrim.b, 135});
					}
				}
				else if (theme.style == SceneryStyle::Waterfall)
				{
					drawRect(window, {x + 12.f, baseY - 195.f}, {124.f, 260.f}, shade);
					if (i % 2 == 0)
					{
						const float shimmer = 95.f + 35.f * std::sin(timeSec * 4.f + static_cast<float>(i));
						drawRect(window, {x + 56.f, baseY - 185.f}, {32.f, 245.f},
							{140, 208, 245, static_cast<std::uint8_t>(shimmer)});
					}
				}
				else
				{
					drawRect(window, {x + 86.f, baseY - 245.f}, {14.f, 280.f}, shade);
					drawRect(window, {x + 122.f, baseY - 210.f}, {10.f, 245.f}, shade);
					sf::CircleShape crown(84.f);
					crown.setScale({1.05f, 0.72f});
					crown.setPosition({x + 28.f, baseY - 305.f});
					crown.setFillColor(shade);
					window.draw(crown);
				}
			}
		}

		drawGradientV(window, {0.f, 540.f}, {static_cast<float>(ScreenWidth), 110.f},
			{theme.skyBottom.r, theme.skyBottom.g, theme.skyBottom.b, 0},
			{theme.skyBottom.r, theme.skyBottom.g, theme.skyBottom.b, 125});
		drawRect(window, {0.f, 648.f}, {static_cast<float>(ScreenWidth), 72.f}, {10, 16, 22});
	}

	void Game::drawWeather() const
	{
		const DungeonTheme& theme = Themes[static_cast<std::size_t>(std::clamp(tier - 1, 0, 14))];
		const float t = animClock.getElapsedTime().asSeconds();

		for (const auto& wp : weatherParticles)
		{
			const auto a = static_cast<std::uint8_t>(wp.alpha);
			switch (theme.weather)
			{
			case WeatherType::Rain:
			{
				sf::RectangleShape drop({1.6f, wp.size});
				drop.setPosition(wp.position);
				drop.setRotation(sf::degrees(11.f));
				drop.setFillColor({172, 212, 248, a});
				window.draw(drop);
				break;
			}
			case WeatherType::Sakura:
			case WeatherType::AutumnLeaves:
			{
				sf::CircleShape petal(wp.size * 0.55f, 4);
				petal.setScale({1.3f, 0.7f});
				petal.setPosition(wp.position);
				petal.setRotation(sf::degrees(wp.phase * 45.f));
				const sf::Color col = (theme.weather == WeatherType::Sakura)
					? sf::Color(250, 168, 196, a)
					: sf::Color(232, 132, 68, a);
				petal.setFillColor(col);
				window.draw(petal);
				break;
			}
			case WeatherType::Fireflies:
			{
				const float pulse = 0.45f + 0.55f * std::sin(t * 3.5f + wp.phase);
				const sf::Color col{186, 255, 168, static_cast<std::uint8_t>(a * pulse)};
				drawGlow(window, wp.position, wp.size * 2.6f, {col.r, col.g, col.b, static_cast<std::uint8_t>(45.f * pulse)});
				sf::CircleShape dot(wp.size * 0.55f);
				dot.setPosition(wp.position);
				dot.setFillColor(col);
				window.draw(dot);
				break;
			}
			case WeatherType::Embers:
			case WeatherType::VoidSparks:
			{
				const sf::Color col = (theme.weather == WeatherType::Embers)
					? sf::Color(255, 132, 62, a)
					: sf::Color(196, 138, 255, a);
				drawGlow(window, wp.position, wp.size * 2.2f, {col.r, col.g, col.b, 48});
				sf::CircleShape dot(wp.size * 0.5f);
				dot.setPosition(wp.position);
				dot.setFillColor(col);
				window.draw(dot);
				break;
			}
			default:
			{
				const sf::Color col = (theme.weather == WeatherType::Snow)
					? sf::Color(238, 246, 255, a)
					: sf::Color(175, 185, 188, static_cast<std::uint8_t>(a * 0.7f));
				sf::CircleShape flake(wp.size * 0.55f);
				flake.setPosition(wp.position);
				flake.setFillColor(col);
				window.draw(flake);
				break;
			}
			}
		}
	}

	void Game::drawLevel() const
	{
		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const float t = animClock.getElapsedTime().asSeconds();

		for (const auto& gap : groundGaps)
		{
			drawGradientV(window, gap.position, {gap.size.x, static_cast<float>(ScreenHeight) - GroundY + 110.f},
				{8, 12, 18, 220}, {2, 4, 8, 255});
			drawRect(window, {gap.position.x, GroundY}, {4.f, 18.f}, {92, 64, 62});
			drawRect(window, {gap.position.x + gap.size.x - 4.f, GroundY}, {4.f, 18.f}, {92, 64, 62});
		}

		for (const auto& plat : platforms)
		{
			if (!plat.isGround)
			{
				assets.drawFloatingPlatform(window, plat);
				continue;
			}
			drawGradientV(window, plat.bounds.position, plat.bounds.size, {18, 12, 24}, {9, 8, 16});
			// Moonlit ninja walkway: plank surface, rope-wrapped posts and clan banners.
			assets.drawDeckGround(window, plat.bounds);
			drawRect(window, {plat.bounds.position.x, plat.bounds.position.y + 6.f}, {plat.bounds.size.x, 3.f}, {18, 24, 29, 140});
			for (float bx = plat.bounds.position.x + 64.f; bx < plat.bounds.position.x + plat.bounds.size.x - 16.f; bx += 64.f)
			{
				drawRect(window, {bx, plat.bounds.position.y + 10.f}, {2.f, 28.f}, {16, 22, 27, 95});
			}
		}

		for (const auto& cp : checkpoints)
		{
			drawRect(window, {cp.position.x - 4.f, cp.position.y - 54.f}, {8.f, 54.f}, {44, 52, 58});
			drawRect(window, {cp.position.x - 14.f, cp.position.y - 60.f}, {28.f, 8.f}, {32, 39, 45});
			drawRect(window, {cp.position.x - 10.f, cp.position.y - 52.f}, {20.f, 18.f}, {22, 29, 34});
			if (cp.activated)
			{
				const float pulse = 0.85f + 0.15f * std::sin(t * 7.f);
				drawGlow(window, {cp.position.x, cp.position.y - 43.f}, 36.f * pulse, {skin.accent.r, skin.accent.g, skin.accent.b, 65});
				drawRect(window, {cp.position.x - 6.f, cp.position.y - 49.f}, {12.f, 12.f}, skin.trail);
			}
			else
			{
				drawRect(window, {cp.position.x - 5.f, cp.position.y - 48.f}, {10.f, 10.f}, {72, 82, 86});
			}
		}

		for (const auto& prop : props)
		{
			assets.drawProp(window, prop, t);
		}

		for (const auto& hazard : hazards)
		{
			assets.drawHazard(window, hazard, t, tier);
		}

		for (const auto& p : pickups)
		{
			if (p.collected) continue;
			const float bobY = std::sin(t * 4.f + p.bobPhase) * 4.5f;
			const sf::Vector2f pos{p.position.x, p.position.y + bobY};
			if (p.type == PickupType::Heart)
			{
				drawGlow(window, pos, 22.f, {255, 90, 110, 58});
				sf::CircleShape orb(9.f);
				orb.setOrigin({9.f, 9.f});
				orb.setPosition(pos);
				orb.setFillColor({248, 88, 108});
				orb.setOutlineThickness(2.f);
				orb.setOutlineColor({255, 198, 206});
				window.draw(orb);
			}
			else if (p.type == PickupType::ShurikenPack)
			{
				drawGlow(window, pos, 22.f, {130, 225, 255, 55});
				sf::CircleShape star(10.f, 4);
				star.setOrigin({10.f, 10.f});
				star.setPosition(pos);
				star.setRotation(sf::degrees(t * 140.f));
				star.setFillColor({155, 232, 255});
				star.setOutlineThickness(1.5f);
				star.setOutlineColor({235, 250, 255});
				window.draw(star);
			}
			else
			{
				drawGlow(window, pos, 24.f, {skin.trail.r, skin.trail.g, skin.trail.b, 68});
				sf::CircleShape orb(9.5f, 6);
				orb.setOrigin({9.5f, 9.5f});
				orb.setPosition(pos);
				orb.setRotation(sf::degrees(t * 90.f));
				orb.setFillColor(skin.accent);
				orb.setOutlineThickness(2.f);
				orb.setOutlineColor(skin.trail);
				window.draw(orb);
			}
		}

		for (const auto& coin : levelCoins)
		{
			if (!coin.collected)
			{
				const float bobY = std::sin(t * 4.2f + coin.bobPhase) * 3.5f;
				drawGlow(window, {coin.position.x, coin.position.y + bobY}, 20.f, {165, 105, 255, 36});
				assets.drawCoin(window, {coin.position.x, coin.position.y + bobY}, 36.f, t);
			}
			else if (coin.collectAnimTimer >= 0.f)
			{
				assets.drawCoinCollect(window, coin.position, 38.f, coin.collectAnimTimer / 0.42f);
			}
		}

		if (gameMode != GameMode::Endless)
		{
			const bool allDefeated = std::none_of(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.alive; });
			const float gateX = WorldWidth - 145.f;
			if (allDefeated && tier != 15)
			{
				drawGlow(window, {gateX + 42.f, GroundY - 56.f}, 64.f, {skin.trail.r, skin.trail.g, skin.trail.b, 65});
			}
			drawRect(window, {gateX, GroundY - 110.f}, {12.f, 110.f}, {38, 22, 28});
			drawRect(window, {gateX + 72.f, GroundY - 110.f}, {12.f, 110.f}, {38, 22, 28});
			drawRect(window, {gateX - 14.f, GroundY - 120.f}, {112.f, 14.f}, {148, 38, 48});
			drawRect(window, {gateX - 6.f, GroundY - 96.f}, {96.f, 8.f}, {112, 32, 42});
			if (tier != 15)
			{
				drawRect(window, {gateX + 14.f, GroundY - 88.f}, {56.f, 88.f},
					allDefeated ? sf::Color(skin.accent.r, skin.accent.g, skin.accent.b, 145) : sf::Color(90, 28, 34, 115));
			}
			if (tier != 15 && std::abs(playerPosition.x - gateX) < 340.f)
			{
				drawCenteredText(window, font, allDefeated ? "PORTAL OPEN  ->" : "SEALED (DEFEAT ALL ENEMIES)", 13,
					{gateX + 42.f, GroundY - 142.f}, allDefeated ? skin.trail : sf::Color(255, 132, 128));
			}
		}
		else
		{
			// Endless Arena left/right dojo spawn torii pillars
			for (float px : {36.f, EndlessWorldWidth - 110.f})
			{
				drawRect(window, {px, GroundY - 96.f}, {10.f, 96.f}, {64, 26, 32});
				drawRect(window, {px + 54.f, GroundY - 96.f}, {10.f, 96.f}, {64, 26, 32});
				drawRect(window, {px - 10.f, GroundY - 106.f}, {84.f, 12.f}, {154, 42, 52});
			}
		}

		if (gameMode != GameMode::Endless && tier == 15) drawPrincessCage();

		for (const auto& enemy : enemies)
		{
			if (!enemy.alive) continue;
			const sf::Vector2f enemyBox = enemyHitboxSize(enemy);
			const float hitboxW = enemyBox.x;
			const float hitboxH = enemyBox.y;

			sf::CircleShape shadow(hitboxW * 0.46f);
			shadow.setScale({1.f, 0.28f});
			shadow.setOrigin({hitboxW * 0.46f, hitboxW * 0.46f});
			shadow.setPosition({enemy.position.x + hitboxW * 0.5f, GroundY - 1.f});
			shadow.setFillColor({0, 0, 0, 95});
			window.draw(shadow);

			if (enemy.boss && enemy.health <= enemy.maxHealth * 0.5f)
			{
				const float pulse = 0.85f + 0.15f * std::sin(t * 9.f);
				drawGlow(window, {enemy.position.x + hitboxW * 0.5f, enemy.position.y + hitboxH * 0.55f},
					62.f * pulse, {255, 65, 82, 55});
			}

			assets.drawEnemySprite(window, enemy, enemy.facingRight, t);

			if (!enemy.boss && (enemy.health < enemy.maxHealth || enemy.type == EnemyType::ShadowBrute))
			{
				const float barW = hitboxW;
				drawRect(window, {enemy.position.x, enemy.position.y - 10.f}, {barW, 4.f}, {32, 24, 28, 210});
				drawRect(window, {enemy.position.x, enemy.position.y - 10.f},
					{barW * std::clamp(enemy.health / enemy.maxHealth, 0.f, 1.f), 4.f},
					enemy.chillTimer > 0.f ? sf::Color(130, 215, 255) : (enemy.stunTimer > 0.f ? sf::Color(255, 220, 110) : sf::Color(238, 76, 86)));
			}

			const bool telegraphing = enemy.meleeWinding ||
				(enemy.boss && (enemy.bossAction == BossAction::TelegraphOrb ||
					enemy.bossAction == BossAction::TelegraphDash ||
					enemy.bossAction == BossAction::TelegraphLeap));
			if (telegraphing)
			{
				drawGlow(window, {enemy.position.x + hitboxW * 0.5f, enemy.position.y - 24.f}, 18.f, {255, 200, 95, 75});
				drawCenteredText(window, font, "!", 24, {enemy.position.x + hitboxW * 0.5f, enemy.position.y - 26.f},
					{255, 218, 110});
			}
			else if (enemy.stunTimer > 0.f)
			{
				drawCenteredText(window, font, "STUNNED", 11, {enemy.position.x + hitboxW * 0.5f, enemy.position.y - 22.f},
					{255, 224, 120});
			}
		}
	}

	void Game::drawPlayer() const
	{
		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const WeaponDef& katana = Katanas[static_cast<std::size_t>(equippedKatana)];

		for (const auto& ghost : afterimages)
		{
			assets.drawNinjaAfterimage(window, ghost, skinIndex);
		}

		const float heightAboveGround = std::max(0.f, GroundY - (playerPosition.y + 62.f));
		const float shadowScale = std::clamp(1.f - heightAboveGround / 320.f, 0.35f, 1.f);
		sf::CircleShape shadow(20.f * shadowScale);
		shadow.setScale({1.15f, 0.3f});
		shadow.setOrigin({20.f * shadowScale, 20.f * shadowScale});
		shadow.setPosition({playerPosition.x + 24.f, GroundY - 1.f});
		shadow.setFillColor({0, 0, 0, static_cast<std::uint8_t>(105.f * shadowScale)});
		window.draw(shadow);

		if (hurtTime > 0.f && static_cast<int>(hurtTime * 18.f) % 2 == 0) return;

		const float t = animClock.getElapsedTime().asSeconds();
		NinjaAnimState state = NinjaAnimState::Idle;
		float stateTime = t;
		float stateDuration = 1.f;

		if (hp <= 0)
		{
			state = NinjaAnimState::Death;
			stateDuration = 0.85f;
			stateTime = stateDuration - deathAnimTimer;
		}
		else if (hurtTime > 0.58f)
		{
			state = NinjaAnimState::Hurt;
			stateTime = t;
		}
		else if (dashTime > 0.f)
		{
			state = NinjaAnimState::Dash;
			stateDuration = 0.16f;
			stateTime = stateDuration - dashTime;
		}
		else if (bloomAnimTimer > 0.f && avatarClass == AvatarClass::Princess)
		{
			// Row 6 frame 3 of her sheet is the royal bloom pose: hold it while
			// the flower opens instead of flickering to an idle frame.
			state = NinjaAnimState::Ultimate;
			stateDuration = 1.2f;
			stateTime = stateDuration - bloomAnimTimer;
		}
		else if (throwTime > 0.f && avatarClass == AvatarClass::Princess)
		{
			// Her orb cast takes priority so the cast row plays, not a blade slash.
			state = NinjaAnimState::Throw;
			stateDuration = std::max(0.08f, attackDuration);
			stateTime = stateDuration - throwTime;
		}
		else if (attackTime > 0.f)
		{
			stateDuration = std::max(0.08f, attackDuration);
			stateTime = stateDuration - attackTime;
			state = (comboStep == 2) ? NinjaAnimState::Slash2 : (comboStep == 3 ? NinjaAnimState::Slash3 : NinjaAnimState::Slash1);
		}
		else if (throwTime > 0.f)
		{
			state = NinjaAnimState::Throw;
			stateDuration = 0.20f;
			stateTime = stateDuration - throwTime;
		}
		else if (shieldTime > 0.f)
		{
			state = NinjaAnimState::Guard;
		}
		else if (crouching)
		{
			state = NinjaAnimState::Crouch;
		}
		else if (!grounded)
		{
			state = (playerVelocity.y < 0.f) ? NinjaAnimState::Jump : NinjaAnimState::Fall;
			stateTime = t;
		}
		else if (playerMoving)
		{
			state = NinjaAnimState::Run;
		}

		const sf::Vector2f feetPos{playerPosition.x + 24.f, playerPosition.y + 62.f};
		assets.drawAvatar(window, avatarClass, feetPos, 1.f, skinIndex, equippedKatana, equippedBow,
			state, stateTime, stateDuration, facingRight);

		if (avatarClass == AvatarClass::Princess && throwTime > 0.f)
		{
			// Skill activation: the sigil gathers in her hand before the orb leaves.
			const float charge = 1.f - std::clamp(throwTime / std::max(0.08f, attackDuration), 0.f, 1.f);
			const sf::Vector2f handPos{playerPosition.x + (facingRight ? 54.f : -6.f), playerPosition.y + 24.f};
			sf::CircleShape sigil(12.f + charge * 12.f);
			sigil.setOrigin({sigil.getRadius(), sigil.getRadius()});
			sigil.setPosition(handPos);
			sigil.setFillColor({royal::Magic.r, royal::Magic.g, royal::Magic.b, 55});
			sigil.setOutlineThickness(2.f);
			sigil.setOutlineColor({royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b,
				static_cast<std::uint8_t>(90.f + charge * 120.f)});
			window.draw(sigil, sf::RenderStates(sf::BlendAdd));
			drawCrownGlyph(window, handPos, 11.f + charge * 11.f,
				{royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b,
					static_cast<std::uint8_t>(120.f + charge * 110.f)});
			for (int i = 0; i < 4; ++i)
			{
				const float ang = charge * 120.f + static_cast<float>(i) * 90.f;
				const float rad = ang * (Pi / 180.f);
				sf::CircleShape rune(2.6f, 4);
				rune.setOrigin({2.6f, 2.6f});
				rune.setPosition(handPos + sf::Vector2f(std::cos(rad), std::sin(rad)) * (sigil.getRadius() * 1.35f));
				rune.setRotation(sf::degrees(45.f));
				rune.setFillColor({royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b, 210});
				window.draw(rune, sf::RenderStates(sf::BlendAdd));
			}
		}

		if (avatarClass == AvatarClass::Princess && (bloomAnimTimer > 0.f || bloomBuffTimer > 0.f))
		{
			// Royal magic is violet on her sheet; the skin colourway no longer
			// dyes her aura blue.
			const sf::Color accent = royal::Magic;
			const sf::Vector2f bloomCenter{playerPosition.x + 24.f, playerPosition.y + 40.f};
			const float progress = bloomAnimTimer > 0.f ? 1.f - std::clamp(bloomAnimTimer / 1.2f, 0.f, 1.f) : 1.f;

			if (bloomBuffTimer > 0.f)
			{
				const float pulse = 0.82f + 0.18f * std::sin(t * 7.5f);
				drawSoftGlow(window, bloomCenter, 58.f * pulse, {royal::Magic.r, royal::Magic.g, royal::Magic.b, 130});

				// Royal Shield bubble that holds the x2 damage aura.
				sf::CircleShape bubble(47.f);
				bubble.setOrigin({47.f, 47.f});
				bubble.setPosition(bloomCenter);
				bubble.setFillColor({royal::Magic.r, royal::Magic.g, royal::Magic.b, 30});
				bubble.setOutlineThickness(2.f);
				bubble.setOutlineColor({royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b, 150});
				window.draw(bubble, sf::RenderStates(sf::BlendAdd));

				// Royal Blossom: petals keep circling her while the buff holds.
				for (int i = 0; i < 7; ++i)
				{
					const float ang = t * 150.f + static_cast<float>(i) * 51.4f;
					const float rad = ang * (Pi / 180.f);
					sf::CircleShape petal(6.5f, 5);
					petal.setScale({1.f, 0.55f});
					petal.setOrigin({6.5f, 6.5f});
					petal.setPosition(bloomCenter + sf::Vector2f(std::cos(rad) * 44.f, std::sin(rad) * 26.f + 4.f));
					petal.setRotation(sf::degrees(ang + 20.f));
					petal.setFillColor({accent.r, accent.g, accent.b, 185});
					window.draw(petal, sf::RenderStates(sf::BlendAdd));
				}

				// Her crown floats over the aura.
				drawCrownGlyph(window, {bloomCenter.x, bloomCenter.y - 74.f + std::sin(t * 3.f) * 3.f}, 30.f,
					{royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b, 190});
			}

			if (bloomAnimTimer > 0.f)
			{
				const auto alpha = static_cast<std::uint8_t>((1.f - progress) * 235.f);
				const float radiusX = 44.f + progress * 165.f;

				// Pillars of royal light rise behind her, as in the skill art.
				for (int i = -1; i <= 1; ++i)
				{
					const float beamHeight = 58.f + 70.f * progress;
					sf::RectangleShape beam({2.f, beamHeight});
					beam.setOrigin({1.f, beamHeight});
					beam.setPosition({bloomCenter.x + static_cast<float>(i) * 34.f,
						GroundY - 8.f - std::abs(static_cast<float>(i)) * 7.f});
					beam.setFillColor({royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b,
						static_cast<std::uint8_t>(static_cast<float>(alpha) * 0.30f)});
					window.draw(beam, sf::RenderStates(sf::BlendAdd));
				}

				// Two magic circles rolling out along the floor.
				for (int ring = 0; ring < 2; ++ring)
				{
					sf::CircleShape circle(radiusX * (ring == 0 ? 1.f : 0.70f));
					circle.setScale({1.f, 0.30f});
					circle.setOrigin({circle.getRadius(), circle.getRadius()});
					circle.setPosition({bloomCenter.x, GroundY - 3.f});
					circle.setFillColor(sf::Color::Transparent);
					circle.setOutlineThickness(ring == 0 ? 3.5f : 2.f);
					circle.setOutlineColor({royal::Magic.r, royal::Magic.g, royal::Magic.b, alpha});
					window.draw(circle, sf::RenderStates(sf::BlendAdd));
				}

				// Rune blades standing around the circle, as in the area attack art.
				for (int i = 0; i < 10; ++i)
				{
					const float ang = static_cast<float>(i) * 36.f;
					const float rad = ang * (Pi / 180.f);
					const float bladeHeight = 22.f + 30.f * progress;
					sf::RectangleShape blade({4.5f, bladeHeight});
					blade.setOrigin({2.25f, bladeHeight});
					blade.setPosition({bloomCenter.x + std::cos(rad) * radiusX * 0.92f,
						GroundY - 4.f + std::sin(rad) * radiusX * 0.26f});
					blade.setRotation(sf::degrees(std::cos(rad) * 16.f));
					blade.setFillColor({royal::Magic.r, royal::Magic.g, royal::Magic.b, alpha});
					window.draw(blade, sf::RenderStates(sf::BlendAdd));
				}

				// Blossom petals sweeping outward.
				for (int i = 0; i < 12; ++i)
				{
					const float ang = static_cast<float>(i) * 30.f + progress * 70.f;
					const float rad = ang * (Pi / 180.f);
					sf::CircleShape petal(10.f + progress * 9.f, 5);
					petal.setScale({1.f, 0.6f});
					petal.setOrigin({petal.getRadius(), petal.getRadius()});
					petal.setPosition(bloomCenter + sf::Vector2f(std::cos(rad) * radiusX, std::sin(rad) * radiusX * 0.62f));
					petal.setRotation(sf::degrees(ang + 18.f));
					petal.setFillColor({accent.r, accent.g, accent.b, alpha});
					window.draw(petal, sf::RenderStates(sf::BlendAdd));
				}

				// The royal crown sigil flares above her.
				drawCrownGlyph(window, {bloomCenter.x, bloomCenter.y - 78.f - progress * 22.f}, 52.f,
					{royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b, alpha});
			}
		}

		if (avatarClass == AvatarClass::Shinobi && attackTime > 0.f && assets.hasSwordTexture())
		{
			const float progress = std::clamp(stateTime / std::max(0.05f, stateDuration), 0.f, 1.f);
			const float startAngle = (comboStep == 2) ? 55.f : -70.f;
			const float endAngle = (comboStep == 2) ? -65.f : (comboStep == 3 ? 82.f : 48.f);
			const float angle = lerp(startAngle, endAngle, progress);
			const float fade = std::sin(progress * Pi);
			const sf::Vector2f handPos{playerPosition.x + (facingRight ? 40.f : 8.f), playerPosition.y + 34.f};
			assets.drawSwordFlourish(window, handPos, facingRight, angle, katana, fade);
		}

		if (shieldTime > 0.f)
		{
			const bool parryActive = parryWindowTimer > 0.f;
			const sf::Color barrierColor = parryActive ? sf::Color(255, 228, 120) : skin.accent;
			drawGlow(window, {playerPosition.x + 24.f, playerPosition.y + 32.f}, 54.f,
				{barrierColor.r, barrierColor.g, barrierColor.b, parryActive ? static_cast<std::uint8_t>(75) : static_cast<std::uint8_t>(36)});
			sf::CircleShape barrier(45.f);
			barrier.setOrigin({45.f, 45.f});
			barrier.setPosition({playerPosition.x + 24.f, playerPosition.y + 32.f});
			barrier.setFillColor({barrierColor.r, barrierColor.g, barrierColor.b, parryActive ? static_cast<std::uint8_t>(55) : static_cast<std::uint8_t>(28)});
			barrier.setOutlineThickness(parryActive ? 3.5f : 2.5f);
			barrier.setOutlineColor({barrierColor.r, barrierColor.g, barrierColor.b, 215});
			window.draw(barrier);
		}
	}

	void Game::drawCombatEffects() const
	{
		for (const auto& proj : projectiles)
		{
			const sf::Color col = proj.parried ? sf::Color(255, 224, 110)
				: (proj.fromPlayer ? proj.tintColor : sf::Color(255, 96, 88));
			drawGlow(window, proj.position, proj.radius * 2.2f, {col.r, col.g, col.b, 55});

			if (proj.isArrow)
			{
				const float angleDeg = std::atan2(proj.velocity.y, proj.velocity.x) * (180.f / Pi);
				if (proj.fromPlayer && assets.hasArrowSprite())
				{
					assets.drawArrowBolt(window, proj.position, angleDeg, proj.isCrit ? 1.18f : 1.f, skinIndex,
						proj.isCrit ? sf::Color(255, 236, 190) : sf::Color::White);
				}
				else
				{
					sf::RectangleShape shaft({26.f, 3.2f});
					shaft.setOrigin({13.f, 1.6f});
					shaft.setPosition(proj.position);
					shaft.setRotation(sf::degrees(angleDeg));
					shaft.setFillColor(col);
					shaft.setOutlineThickness(0.8f);
					shaft.setOutlineColor(sf::Color::White);
					window.draw(shaft);
				}
			}
			else if (proj.isOrb)
			{
				// Royal Magic projectile: a violet sphere with a crown sigil at its heart.
				const float speed = std::hypot(proj.velocity.x, proj.velocity.y);
				const sf::Vector2f dir = (speed > 1.f) ? sf::Vector2f{proj.velocity.x / speed, proj.velocity.y / speed}
					: sf::Vector2f{1.f, 0.f};

				// Sparkle streak trailing behind the orb.
				for (int i = 1; i <= 3; ++i)
				{
					const sf::Vector2f tail = proj.position - dir * (static_cast<float>(i) * proj.radius * 0.95f);
					sf::CircleShape spark(proj.radius * (0.40f - static_cast<float>(i) * 0.07f), 4);
					spark.setOrigin({spark.getRadius(), spark.getRadius()});
					spark.setPosition(tail);
					spark.setRotation(sf::degrees(45.f));
					spark.setFillColor({col.r, col.g, col.b, static_cast<std::uint8_t>(185 - i * 45)});
					window.draw(spark, sf::RenderStates(sf::BlendAdd));
				}

				drawSoftGlow(window, proj.position, proj.radius * 2.4f, {col.r, col.g, col.b, 130});

				sf::CircleShape body(proj.radius);
				body.setOrigin({body.getRadius(), body.getRadius()});
				body.setPosition(proj.position);
				body.setFillColor({royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b, 205});
				window.draw(body);

				sf::CircleShape rim(proj.radius * 1.08f);
				rim.setOrigin({rim.getRadius(), rim.getRadius()});
				rim.setPosition(proj.position);
				rim.setFillColor(sf::Color::Transparent);
				rim.setOutlineThickness(2.2f);
				rim.setOutlineColor({col.r, col.g, col.b, 235});
				window.draw(rim);

				drawCrownGlyph(window, proj.position, proj.radius * 1.25f,
					proj.isCrit ? sf::Color(255, 246, 214, 245) : sf::Color(242, 228, 255, 210));
			}
			else if (proj.isBossOrb)
			{
				sf::CircleShape orb(proj.radius);
				orb.setOrigin({proj.radius, proj.radius});
				orb.setPosition(proj.position);
				orb.setFillColor(col);
				orb.setOutlineThickness(2.f);
				orb.setOutlineColor({255, 232, 185});
				window.draw(orb);
			}
			else
			{
				sf::CircleShape star(proj.radius, 4);
				star.setOrigin({proj.radius, proj.radius});
				star.setPosition(proj.position);
				star.setRotation(sf::degrees(proj.rotation));
				star.setFillColor(col);
				star.setOutlineThickness(1.f);
				star.setOutlineColor(sf::Color::White);
				window.draw(star);
			}
		}

		for (const auto& p : particles)
		{
			const float ratio = std::clamp(p.life / std::max(0.01f, p.maxLife), 0.f, 1.f);
			sf::CircleShape dot(p.size * (0.4f + 0.6f * ratio));
			dot.setOrigin({dot.getRadius(), dot.getRadius()});
			dot.setPosition(p.position);
			dot.setFillColor({p.color.r, p.color.g, p.color.b, static_cast<std::uint8_t>(235.f * ratio)});
			if (p.additive) window.draw(dot, sf::RenderStates(sf::BlendAdd));
			else window.draw(dot);
		}

		for (const auto& ft : floatingTexts)
		{
			const float ratio = std::clamp(ft.life / std::max(0.01f, ft.maxLife), 0.f, 1.f);
			const sf::Color col{ft.color.r, ft.color.g, ft.color.b, static_cast<std::uint8_t>(255.f * ratio)};
			drawCenteredText(window, font, ft.text, ft.size, ft.position, col, true);
		}
	}

	void Game::drawSettingsButton(sf::RenderTarget& target) const
	{
		const sf::FloatRect btnRect = makeRect(1086.f, 40.f, 178.f, 32.f);
		const bool hovered = isHovering(btnRect);
		drawNinjaPanel(target, {1086.f, 40.f}, {178.f, 32.f},
			hovered ? sf::Color(70, 34, 96, 248) : sf::Color(50, 22, 72, 240),
			hovered ? sf::Color(44, 20, 62, 248) : sf::Color(28, 12, 44, 240),
			hovered ? ui::BorderBright : ui::Border,
			ui::Accent, hovered);

		// Gear glyph
		const sf::Vector2f gearPos{1104.f, 56.f};
		const float spin = animClock.getElapsedTime().asSeconds() * 22.f;
		for (int i = 0; i < 6; ++i)
		{
			sf::RectangleShape tooth({3.4f, 5.2f});
			tooth.setOrigin({1.7f, 9.4f});
			tooth.setPosition(gearPos);
			tooth.setRotation(sf::degrees(spin + static_cast<float>(i) * 60.f));
			tooth.setFillColor(ui::BorderBright);
			target.draw(tooth);
		}
		sf::CircleShape gear(5.4f);
		gear.setOrigin({5.4f, 5.4f});
		gear.setPosition(gearPos);
		gear.setFillColor(ui::BorderBright);
		target.draw(gear);
		sf::CircleShape gearHole(2.2f);
		gearHole.setOrigin({2.2f, 2.2f});
		gearHole.setPosition(gearPos);
		gearHole.setFillColor({40, 18, 60});
		target.draw(gearHole);

		drawText(target, font, "SETTINGS", 12, {1122.f, 48.f}, ui::Text);
		drawText(target, font, "P", 11, {1222.f, 49.f}, ui::TextDim);
	}

	void Game::drawHud(sf::RenderTarget& target) const
	{
		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const DungeonTheme& theme = Themes[static_cast<std::size_t>(std::clamp(tier - 1, 0, 14))];
		const WeaponDef& weapon = (avatarClass == AvatarClass::Shinobi)
			? Katanas[static_cast<std::size_t>(equippedKatana)]
			: Bows[static_cast<std::size_t>(equippedBow)];
		const float t = animClock.getElapsedTime().asSeconds();

		// Violet lacquer top HUD bar (purple UI kit palette)
		drawGradientV(target, {0.f, 0.f}, {static_cast<float>(ScreenWidth), 100.f}, {30, 12, 46, 240}, {46, 20, 70, 228});
		drawRect(target, {0.f, 99.f}, {static_cast<float>(ScreenWidth), 2.f}, {ui::Border.r, ui::Border.g, ui::Border.b, 170});
		drawRect(target, {0.f, 101.f}, {static_cast<float>(ScreenWidth), 1.f}, {216, 170, 255, 26});

		// Diamond avatar medallion
		const sf::Vector2f medallion{60.f, 48.f};
		drawGlow(target, medallion, 54.f, {ui::Accent.r, ui::Accent.g, ui::Accent.b, 42});
		sf::RectangleShape diamond({60.f, 60.f});
		diamond.setOrigin({30.f, 30.f});
		diamond.setPosition(medallion);
		diamond.setRotation(sf::degrees(45.f));
		diamond.setFillColor({22, 10, 36, 240});
		diamond.setOutlineThickness(2.2f);
		diamond.setOutlineColor(ui::BorderBright);
		target.draw(diamond);
		sf::RectangleShape diamondInner({52.f, 52.f});
		diamondInner.setOrigin({26.f, 26.f});
		diamondInner.setPosition(medallion);
		diamondInner.setRotation(sf::degrees(45.f));
		diamondInner.setFillColor(sf::Color::Transparent);
		diamondInner.setOutlineThickness(1.f);
		diamondInner.setOutlineColor({ui::Accent.r, ui::Accent.g, ui::Accent.b, 120});
		target.draw(diamondInner);
		assets.drawAvatar(target, avatarClass, {medallion.x, medallion.y + 27.f}, 0.5f, skinIndex,
			equippedKatana, equippedBow, NinjaAnimState::Idle, t, 1.f, true);

		// Level + dungeon line
		drawShadowText(target, font, "Lv. " + std::to_string(gameMode == GameMode::Endless ? currentWave : tier),
			20, {118.f, 2.f}, ui::BorderBright);
		if (gameMode == GameMode::Endless)
		{
			drawText(target, font, "ENDLESS DOJO  /  WAVE " + std::to_string(currentWave), 12, {178.f, 8.f}, ui::Text);
			drawText(target, font, "BEST WAVE  " + std::to_string(highestWave), 11, {178.f, 25.f},
				newWaveRecord ? sf::Color(150, 255, 185) : ui::TextDim);
		}
		else
		{
			const std::string modeLabel = (gameMode == GameMode::Normal) ? "NORMAL" : "NIGHTMARE";
			drawText(target, font, "TIER " + std::to_string(tier) + "  /  " + theme.name, 12, {178.f, 8.f}, ui::Text);
			drawText(target, font, modeLabel, 11, {178.f, 25.f},
				gameMode == GameMode::Nightmare ? sf::Color(255, 113, 120) : ui::TextDim);
		}

		const auto drawHeartIcon = [&](sf::Vector2f c, float r, sf::Color fill)
		{
			sf::CircleShape lobe(r * 0.6f);
			lobe.setOrigin({r * 0.6f, r * 0.6f});
			lobe.setPosition({c.x - r * 0.45f, c.y - r * 0.3f});
			lobe.setFillColor(fill);
			target.draw(lobe);
			lobe.setPosition({c.x + r * 0.45f, c.y - r * 0.3f});
			target.draw(lobe);
			sf::ConvexShape tip(3);
			tip.setPoint(0, {c.x - r, c.y - r * 0.05f});
			tip.setPoint(1, {c.x + r, c.y - r * 0.05f});
			tip.setPoint(2, {c.x, c.y + r});
			tip.setFillColor(fill);
			target.draw(tip);
		};

		const auto drawHudBar = [&](sf::Vector2f pos, sf::Vector2f size, float ratio,
			sf::Color fill, sf::Color edge, const std::string& label)
		{
			drawRect(target, pos + sf::Vector2f(3.f, 4.f), size, {0, 0, 0, 120});
			drawRect(target, pos, size, ui::Track);
			if (ratio > 0.f)
			{
				const sf::Vector2f fillSize{std::max(2.f, size.x * std::clamp(ratio, 0.f, 1.f)), size.y};
				drawGradientV(target, pos, fillSize, lerpColor(fill, sf::Color::White, 0.16f), fill);
				drawRect(target, pos, {fillSize.x, 2.f}, {edge.r, edge.g, edge.b, 185});
			}
			sf::RectangleShape frame(size);
			frame.setPosition(pos);
			frame.setFillColor(sf::Color::Transparent);
			frame.setOutlineThickness(1.6f);
			frame.setOutlineColor(ui::Border);
			target.draw(frame);
			sf::ConvexShape tip(3);
			tip.setPoint(0, {pos.x + size.x + 1.f, pos.y});
			tip.setPoint(1, {pos.x + size.x + 13.f, pos.y + size.y * 0.5f});
			tip.setPoint(2, {pos.x + size.x + 1.f, pos.y + size.y});
			tip.setFillColor({ui::Border.r, ui::Border.g, ui::Border.b, 205});
			target.draw(tip);
			if (!label.empty())
			{
				drawCenteredText(target, font, label, static_cast<unsigned>(std::max(10.f, size.y * 0.56f)),
					{pos.x + size.x * 0.5f, pos.y + size.y * 0.5f}, {255, 248, 252});
			}
		};

		// HP bar
		const int hpMax = std::max(1, healthCapacity());
		const float lowHpPulse = (hp == 1) ? (0.92f + 0.08f * std::sin(t * 9.f)) : 1.f;
		drawHeartIcon({126.f, 38.f}, 9.f, ui::HpFill);
		drawHudBar({146.f, 26.f}, {260.f, 24.f},
			(static_cast<float>(hp) / static_cast<float>(hpMax)) * lowHpPulse, ui::HpFill, ui::HpEdge,
			"HP " + std::to_string(hp) + " / " + std::to_string(hpMax));

		// MP-style charge bar for the kunai / shuriken pool
		const std::string secLabel = (avatarClass == AvatarClass::Shinobi) ? "SHURIKEN" : "KUNAI";
		sf::CircleShape droplet(8.5f, 10);
		droplet.setOrigin({8.5f, 8.5f});
		droplet.setPosition({126.f, 68.f});
		droplet.setFillColor(ui::MpFill);
		droplet.setOutlineThickness(1.5f);
		droplet.setOutlineColor(ui::MpEdge);
		target.draw(droplet);
		drawHudBar({146.f, 58.f}, {220.f, 20.f}, static_cast<float>(ammo) / 5.f, ui::MpFill, ui::MpEdge,
			secLabel + " " + std::to_string(ammo) + " / 5");
		if (ammo < 5)
		{
			const int rechargeLevel = (avatarClass == AvatarClass::Princess) ? royalFocusLevel : shurikenLevel;
			const float regenDelay = std::max(2.1f, (avatarClass == AvatarClass::Marksman ? 3.5f : 4.4f) - static_cast<float>(rechargeLevel) * 0.16f);
			drawRect(target, {146.f, 80.f}, {220.f, 3.f}, ui::Track);
			drawRect(target, {146.f, 80.f}, {220.f * std::clamp(ammoRegenTimer / regenDelay, 0.f, 1.f), 3.f}, ui::MpEdge);
		}

		// Class, weapon and cooldowns
		const std::string clsTag = (avatarClass == AvatarClass::Shinobi) ? "SHINOBI"
			: (avatarClass == AvatarClass::Marksman ? "MARKSMAN" : "MOON PRINCESS");
		const std::string gearTag = (avatarClass == AvatarClass::Princess) ? "MOONFIRE ORB" : std::string(weapon.name);
		drawText(target, font, clsTag + "  |  " + gearTag, 12, {434.f, 8.f}, weapon.glowColor);

		const std::string guardStr = (shieldCooldown <= 0.f) ? "READY" : (std::to_string(static_cast<int>(std::ceil(shieldCooldown))) + "s");
		drawText(target, font, "PARRY F  " + guardStr, 12, {434.f, 30.f},
			shieldCooldown <= 0.f ? ui::BorderBright : ui::TextDim);

		const std::string dashStr = (dashCooldown <= 0.f) ? "READY" : "CD";
		drawText(target, font, "DASH SHIFT  " + dashStr, 12, {586.f, 30.f},
			dashCooldown <= 0.f ? ui::BorderBright : ui::TextDim);

		const std::string forgeTag = (avatarClass == AvatarClass::Princess)
			? "MAGIC F" + std::to_string(royalFocusLevel) + "/B" + std::to_string(moonBloomLevel)
			: "FORGE " + std::to_string(swordLevel) + "/" + std::to_string(shurikenLevel);
		drawText(target, font, forgeTag, 12, {434.f, 56.f}, ui::TextDim);

		// Kills + coin pills
		drawNinjaPanel(target, {760.f, 4.f}, {124.f, 28.f}, {52, 24, 74, 238}, {30, 14, 46, 238},
			ui::Border, ui::BorderBright, false);
		drawCenteredText(target, font, "KILLS " + std::to_string(runKills), 12, {822.f, 18.f}, ui::Text);

		drawNinjaPanel(target, {906.f, 4.f}, {172.f, 30.f}, {52, 24, 74, 240}, {30, 14, 46, 240},
			ui::Border, ui::BorderBright, false);
		assets.drawCoin(target, {926.f, 19.f}, 22.f, t);
		drawText(target, font, std::to_string(coins), 16, {948.f, 8.f}, ui::Gold);
		drawSettingsButton(target);

		// Ultimate charge, drawn as the kit's bottom experience bar
		const bool ultReady = (ultimate >= 100.f);
		const std::string ultName = (avatarClass == AvatarClass::Marksman) ? "ARROW RAIN  E"
			: (avatarClass == AvatarClass::Princess ? "MOON BLOOM  E" : "PHANTOM  E");
		drawNinjaPanel(target, {16.f, 662.f}, {604.f, 26.f}, {54, 24, 78, 238}, {30, 14, 46, 238},
			ultReady ? ui::BorderBright : ui::Border, ui::Accent, ultReady);
		drawText(target, font, ultReady ? ultName + " READY" : ultName, 12, {28.f, 669.f},
			ultReady ? ui::BorderBright : ui::Text);
		drawRect(target, {160.f, 671.f}, {400.f, 9.f}, ui::Track);
		if (ultimate > 0.f)
		{
			drawGradientV(target, {160.f, 671.f}, {400.f * std::clamp(ultimate / 100.f, 0.f, 1.f), 9.f},
				lerpColor(ui::Accent, sf::Color::White, 0.35f), ultReady ? ui::BorderBright : ui::Accent);
		}
		const std::string ultPct = std::to_string(static_cast<int>(ultimate)) + "%";
		drawText(target, font, ultPct, 12, {568.f, 668.f}, ultReady ? ui::BorderBright : ui::Text);

		if (bloomBuffTimer > 0.f)
		{
			drawNinjaPanel(target, {16.f, 630.f}, {252.f, 26.f}, {70, 30, 92, 240}, {38, 16, 56, 240},
				ui::BorderBright, skin.trail, true);
			drawCenteredText(target, font,
				"MOON BLOOM  x2 DAMAGE  " + std::to_string(static_cast<int>(std::ceil(bloomBuffTimer))) + "s",
				12, {142.f, 643.f}, skin.trail);
		}

		// Minimap strip or Endless wave status
		if (gameMode != GameMode::Endless)
		{
			const float mapX = 28.f;
			const float mapW = 240.f;
			drawRect(target, {mapX, 111.f}, {mapW, 4.f}, {ui::Track.r, ui::Track.g, ui::Track.b, 220});
			for (const auto& cp : checkpoints)
			{
				const float cx = mapX + (cp.position.x / WorldWidth) * mapW;
				drawRect(target, {cx - 2.f, 108.f}, {4.f, 10.f}, cp.activated ? skin.accent : sf::Color(110, 125, 130));
			}
			for (const auto& enemy : enemies)
			{
				if (!enemy.alive) continue;
				const float ex = mapX + (enemy.position.x / WorldWidth) * mapW;
				drawRect(target, {ex - 2.f, 109.f}, {enemy.boss ? 6.f : 4.f, 7.f}, {244, 78, 88});
			}
			const float px = mapX + (playerPosition.x / WorldWidth) * mapW;
			drawRect(target, {px - 3.f, 107.f}, {6.f, 11.f}, skin.trail);
		}
		else
		{
			const int aliveCount = static_cast<int>(std::count_if(enemies.begin(), enemies.end(),
				[](const Enemy& e) { return e.alive; }));
			drawNinjaPanel(target, {22.f, 106.f}, {240.f, 30.f}, {48, 20, 68, 232}, {28, 12, 44, 232},
				ui::Border, ui::Accent, false);
			drawCenteredText(target, font,
				aliveCount > 0 ? ("FOES REMAINING: " + std::to_string(aliveCount)) : "NEXT WAVE PREPARING...",
				12, {142.f, 121.f}, aliveCount > 0 ? sf::Color(255, 165, 190) : sf::Color(156, 245, 190));
		}

		if (styleCombo >= 2)
		{
			drawNinjaPanel(target, {1078.f, 108.f}, {176.f, 48.f}, {58, 26, 78, 235}, {32, 14, 46, 235},
				ui::BorderBright, ui::BorderBright, true);
			drawCenteredText(target, font, std::to_string(styleCombo) + " HIT COMBO!", 17, {1166.f, 132.f}, ui::BorderBright);
		}

		// Boss bar (Campaign boss tiers OR Endless Boss waves)
		float bossHp = 0.f;
		float bossMaxHp = 0.f;
		bool bossAlive = false;
		EnemyType bossType = EnemyType::BossOni;
		for (const auto& enemy : enemies)
		{
			if (!enemy.boss) continue;
			bossMaxHp += enemy.maxHealth;
			bossHp += std::max(0.f, enemy.health);
			bossAlive = bossAlive || enemy.alive;
			bossType = enemy.type;
		}
		if (bossAlive && bossMaxHp > 0.f)
		{
			const std::string name = (bossType == EnemyType::BossOni) ? "IRON ONI CRUSHER"
				: (bossType == EnemyType::BossKunoichi ? "PHANTOM KUNOICHI TWINS" : "DEMON SHOGUN KURO");
			drawNinjaPanel(target, {390.f, 106.f}, {500.f, 42.f}, {58, 22, 74, 235}, {32, 12, 44, 235},
				ui::BorderBright, ui::Accent, true);
			drawCenteredText(target, font, name, 13, {640.f, 119.f}, {255, 214, 226});
			drawRect(target, {412.f, 133.f}, {456.f, 8.f}, ui::Track);
			drawRect(target, {412.f, 133.f}, {456.f * std::clamp(bossHp / bossMaxHp, 0.f, 1.f), 8.f}, ui::HpFill);
		}

		if (levelTime < 8.5f && playerPosition.x < 700.f)
		{
			const std::string controls = (avatarClass == AvatarClass::Marksman)
				? "A/D MOVE  |  SPACE JUMP  |  SHIFT DASH  |  M1/J BOW SHOT  |  M2/L KUNAI SWEEP  |  F PARRY  |  E ARROW RAIN"
				: "A/D MOVE  |  SPACE JUMP  |  SHIFT DASH  |  M1/J KATANA SLASH  |  M2/L SHURIKEN  |  F PARRY  |  E PHANTOM BLITZ";
			drawCenteredText(target, font, controls, 12, {640.f, 702.f}, {205, 220, 218});
		}
	}

	void Game::drawLoading(sf::RenderTarget& target) const
	{
		const float w = static_cast<float>(ScreenWidth);
		const float h = static_cast<float>(ScreenHeight);
		const float t = animClock.getElapsedTime().asSeconds();
		target.clear({6, 3, 12});

		auto hGradient = [&](float x, float y, float width, float height, sf::Color leftColor, sf::Color rightColor)
		{
			sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
			quad[0] = {{x, y}, leftColor};
			quad[1] = {{x + width, y}, rightColor};
			quad[2] = {{x, y + height}, leftColor};
			quad[3] = {{x + width, y + height}, rightColor};
			target.draw(quad);
		};
		auto trackedText = [&](const std::string& value, unsigned size, sf::Vector2f position, sf::Color color, float spacing)
		{
			sf::Text text(font, value, size);
			text.setFillColor(color);
			text.setLetterSpacing(spacing);
			text.setPosition(position);
			target.draw(text);
		};
		auto trackedTextRight = [&](const std::string& value, unsigned size, float rightX, float y, sf::Color color, float spacing)
		{
			sf::Text text(font, value, size);
			text.setFillColor(color);
			text.setLetterSpacing(spacing);
			const sf::FloatRect bounds = text.getLocalBounds();
			text.setPosition({rightX - bounds.position.x - bounds.size.x, y});
			target.draw(text);
		};

		// Key art with a slow breathing push-in.
		if (assets.hasTitleArt())
		{
			const sf::Texture& art = assets.titleArtTexture();
			sf::Sprite sprite(art);
			const sf::Vector2f artSize{static_cast<float>(art.getSize().x), static_cast<float>(art.getSize().y)};
			const float zoom = 1.06f + std::sin(t * 0.24f) * 0.015f;
			const float scale = std::max(w / artSize.x, h / artSize.y) * zoom;
			sprite.setOrigin(artSize * 0.5f);
			sprite.setScale({scale, scale});
			sprite.setPosition({w * 0.5f, h * 0.5f - 10.f + std::sin(t * 0.31f) * 5.f});
			target.draw(sprite);
		}
		else
		{
			drawGradientV(target, {0.f, 0.f}, {w, h}, {34, 11, 58}, {6, 2, 12});
			drawGlow(target, {w * 0.5f, 330.f}, 300.f, {120, 50, 200, 40});
		}

		// Violet grade, top falloff into the cinematic loading dock, side vignette.
		drawGradientV(target, {0.f, 0.f}, {w, 116.f}, {3, 1, 8, 205}, {3, 1, 8, 0});
		drawGradientV(target, {0.f, 0.f}, {w, h}, {18, 6, 34, 34}, {4, 1, 10, 96});
		drawGradientV(target, {0.f, 470.f}, {w, 142.f}, {3, 0, 8, 0}, {3, 0, 8, 208});
		drawRect(target, {0.f, 612.f}, {w, h - 612.f}, {3, 0, 8, 190});
		hGradient(0.f, 0.f, 300.f, h, {0, 0, 0, 145}, {0, 0, 0, 0});
		hGradient(w - 300.f, 0.f, 300.f, h, {0, 0, 0, 0}, {0, 0, 0, 145});

		// Faint chakra bloom behind the wordmark.
		drawGlow(target, {340.f + std::sin(t * 0.5f) * 40.f, 262.f}, 200.f, {96, 32, 170, 12});

		// Sakura petals and chakra embers drifting over the art.
		for (const auto& petal : loadingPetals)
		{
			sf::ConvexShape shape(4);
			shape.setPoint(0, {0.f, -petal.size});
			shape.setPoint(1, {petal.size * 0.62f, 0.f});
			shape.setPoint(2, {0.f, petal.size * 1.15f});
			shape.setPoint(3, {-petal.size * 0.5f, 0.f});
			shape.setPosition(petal.position);
			shape.setRotation(sf::degrees(petal.rotation));
			shape.setFillColor(petal.color);
			target.draw(shape);
		}

		// Header crest
		drawShurikenGlyph(target, {52.f, 40.f}, 11.f, t * 72.f, ui::BorderBright);
		sf::Text wordmark(font, "NINJA LIRUX", 15);
		wordmark.setFillColor({238, 230, 250});
		wordmark.setLetterSpacing(3.4f);
		wordmark.setPosition({76.f, 27.f});
		target.draw(wordmark);
		trackedText("2.0", 15, {264.f, 27.f}, {240, 58, 72}, 1.f);
		trackedTextRight("SHADOW ENGINE  /  v2.0", 11, 1234.f, 31.f, {192, 166, 222, 185}, 2.4f);

		// Progress readout
		const std::string stageLabel = loadingReady ? "THE SHADOW GATE IS OPEN"
			: (assets.loadingProgress() >= 1.f && !audioReady ? "TUNING THE WAR DRUMS"
				: assets.loadingStageLabel(assets.loadingStageIndex()));

		hGradient(96.f, 556.f, 544.f, 1.4f, {150, 96, 232, 0}, {150, 96, 232, 165});
		hGradient(640.f, 556.f, 544.f, 1.4f, {150, 96, 232, 165}, {150, 96, 232, 0});
		trackedText("LOADING", 10, {96.f, 564.f}, {202, 174, 232, 235}, 4.f);
		drawShurikenGlyph(target, {103.f, 595.f}, 5.f, t * 150.f, ui::Accent);
		trackedText(stageLabel, 17, {118.f, 583.f},
			loadingReady ? sf::Color(255, 238, 210) : sf::Color(242, 232, 252), 1.6f);
		trackedText(loading::Tips[static_cast<std::size_t>(loadingTipIndex) % loading::Tips.size()],
			12, {118.f, 614.f}, {196, 174, 220}, 0.6f);

		const int percent = static_cast<int>(std::round(loadingShown * 100.f));
		const std::string percentText = std::to_string(percent) + "%";
		sf::Text percentObj(font, percentText, 42);
		percentObj.setFillColor(loadingReady ? sf::Color(255, 240, 214) : sf::Color(240, 230, 252));
		percentObj.setLetterSpacing(1.f);
		const sf::FloatRect percentBounds = percentObj.getLocalBounds();
		const sf::Vector2f percentPos{1184.f - percentBounds.position.x - percentBounds.size.x, 566.f - percentBounds.position.y};
		sf::Text percentShadow(font, percentText, 42);
		percentShadow.setFillColor({4, 0, 10, 170});
		percentShadow.setLetterSpacing(1.f);
		percentShadow.setPosition(percentPos + sf::Vector2f(2.f, 2.f));
		target.draw(percentShadow);
		percentObj.setPosition(percentPos);
		target.draw(percentObj);

		// Lacquer progress blade
		const float bx = 96.f, by = 648.f, bw = 1088.f, bh = 15.f;
		const float fill = std::clamp(loadingShown, 0.f, 1.f);
		drawRect(target, {bx - 1.f, by - 1.f}, {bw + 2.f, bh + 2.f}, {12, 4, 22, 235});
		drawRect(target, {bx, by}, {bw, bh}, {24, 9, 38, 248});
		if (fill > 0.002f)
		{
			const float fw = bw * fill;
			const sf::Color left{92, 26, 186};
			const sf::Color right{206, 116, 255};
			sf::VertexArray gradient(sf::PrimitiveType::TriangleStrip, 4);
			gradient[0] = {{bx, by}, left};
			gradient[1] = {{bx + fw, by}, right};
			gradient[2] = {{bx, by + bh}, left};
			gradient[3] = {{bx + fw, by + bh}, right};
			target.draw(gradient);
			drawRect(target, {bx, by}, {fw, 2.f}, {238, 200, 255, 145});
			drawGlow(target, {bx + fw, by + bh * 0.5f}, 19.f, {210, 140, 255, 95});
			drawRect(target, {bx + fw - 2.f, by - 4.f}, {3.f, bh + 8.f}, {250, 236, 255, 235});
		}
		for (int i = 1; i < 10; ++i)
		{
			drawRect(target, {bx + bw * static_cast<float>(i) / 10.f, by}, {1.f, bh}, {6, 2, 12, 95});
		}
		sf::RectangleShape barFrame({bw, bh});
		barFrame.setPosition({bx, by});
		barFrame.setFillColor(sf::Color::Transparent);
		barFrame.setOutlineThickness(1.2f);
		barFrame.setOutlineColor({178, 120, 244, 205});
		target.draw(barFrame);

		const int stageNumber = std::clamp(assets.loadingStageIndex() + 1, 0, assets.loadingStageCount());
		trackedText("SHADOW VAULT  " + std::to_string(stageNumber) + " / " + std::to_string(assets.loadingStageCount()),
			10, {96.f, 672.f}, {188, 162, 216, 215}, 2.2f);
		trackedTextRight("NEON MOON ENGINE  v2.0", 10, 1184.f, 672.f, {188, 162, 216, 215}, 2.2f);

		if (loadingReady)
		{
			const float pulse = 0.5f + 0.5f * std::sin(t * 4.2f);
			sf::Text prompt(font, "PRESS ENTER TO UNSHEATHE THE BLADE", 14);
			prompt.setLetterSpacing(2.4f);
			prompt.setFillColor({255, 236, 200, static_cast<std::uint8_t>(130.f + pulse * 125.f)});
			const sf::FloatRect promptBounds = prompt.getLocalBounds();
			prompt.setPosition({w * 0.5f - promptBounds.position.x - promptBounds.size.x * 0.5f, 688.f});
			target.draw(prompt);

			sf::RectangleShape rim({w - 2.f, h - 2.f});
			rim.setPosition({1.f, 1.f});
			rim.setFillColor(sf::Color::Transparent);
			rim.setOutlineThickness(2.f);
			rim.setOutlineColor({178, 120, 244, static_cast<std::uint8_t>(40.f + pulse * 70.f)});
			target.draw(rim);
		}
	}

	void Game::drawTitle() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {7, 10, 16, 168});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const float t = animClock.getElapsedTime().asSeconds();

		// Crimson shinobi banner seal
		drawNinjaPanel(window, {110.f, 128.f}, {520.f, 390.f}, {16, 18, 28, 220}, {10, 12, 18, 225},
			{196, 56, 68}, skin.accent, true);

		drawShurikenGlyph(window, {148.f, 166.f}, 11.f, t * 48.f, {235, 76, 86});
		drawShadowText(window, font, "SHINOBI CHRONICLES", 16, {172.f, 156.f}, {235, 92, 100});
		drawShadowText(window, font, "NINJA", 32, {136.f, 190.f}, skin.accent);
		drawShadowText(window, font, "LIRUX", 112, {128.f, 212.f}, {244, 246, 239}, {4.f, 4.f});
		drawShadowText(window, font, "2.0", 34, {465.f, 278.f}, {255, 206, 120});

		drawKatanaDivider(window, {138.f, 344.f}, 445.f, {225, 72, 82});
		drawText(window, font, "Two avatars. Fifteen dungeons. Endless wave survival.", 18, {140.f, 362.f}, {208, 222, 224});
		drawText(window, font, "Wield forged katanas, precision bows, and perfect parry.", 14, {140.f, 392.f}, {158, 178, 184});

		const sf::FloatRect startBtn = makeRect(140.f, 438.f, 420.f, 52.f);
		const bool hovered = isHovering(startBtn);
		drawNinjaPanel(window, {140.f, 438.f}, {420.f, 52.f},
			hovered ? sf::Color(110, 32, 40, 245) : sf::Color(48, 20, 28, 238),
			hovered ? sf::Color(64, 18, 26, 245) : sf::Color(24, 12, 18, 238),
			hovered ? sf::Color(255, 210, 125) : sf::Color(220, 68, 78),
			skin.trail, hovered);
		drawCenteredText(window, font, "ENTER / CLICK  -  UNSHEATHE BLADE", 15, {350.f, 464.f}, {255, 224, 152});

		drawText(window, font, "MOVE A/D   JUMP SPACE   DASH SHIFT   PRIMARY M1/J   SECONDARY M2/L   PARRY F   ULTIMATE E",
			13, {120.f, 658.f}, {178, 194, 198});

		// Showcase both avatars on the right!
		drawGlow(window, {915.f, 400.f}, 110.f, {skin.accent.r, skin.accent.g, skin.accent.b, 35});
		drawGlow(window, {1085.f, 415.f}, 95.f, {244, 82, 92, 32});
		assets.drawAvatar(window, AvatarClass::Shinobi, {905.f, 500.f}, 2.1f, skinIndex, equippedKatana, equippedBow,
			NinjaAnimState::Idle, t, 1.f, false);
		assets.drawAvatar(window, AvatarClass::Marksman, {1085.f, 500.f}, 2.0f, skinIndex, equippedKatana, equippedBow,
			NinjaAnimState::Idle, t + 1.1f, 1.f, false);
		drawCenteredText(window, font, "SHADOW SHINOBI", 12, {905.f, 526.f}, skin.accent);
		drawCenteredText(window, font, "MARKSMAN ASSASSIN", 12, {1085.f, 526.f}, {255, 165, 145});
	}

	void Game::drawStorySelect() const
	{
		static const std::array<const char*, 3> titles{{
			"PATH OF THE SHADOW INITIATE",
			"VENGEANCE OF THE CRIMSON MOON",
			"LEGEND OF THE CYBER RONIN"
		}};
		static const std::array<const char*, 3> summaries{{
			"A young shinobi steps beyond the bamboo mist to face the fifteen gates.",
			"A fallen clan's katana awakens beneath the blood-stained eclipse.",
			"The Shogun's citadel holds a captive moon princess. Break her chains."
		}};

		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 208});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		drawShadowText(window, font, "CHOOSE YOUR STORY & AVATAR", 34, {74.f, 58.f}, {244, 246, 239});
		drawKatanaDivider(window, {74.f, 112.f}, 540.f, {220, 68, 78});

		for (int i = 0; i < 3; ++i)
		{
			const float y = 175.f + static_cast<float>(i) * 108.f;
			const sf::FloatRect cardRect = makeRect(160.f, y, 960.f, 82.f);
			const bool selected = (i == storyIndex);
			const bool hovered = isHovering(cardRect);
			drawNinjaPanel(window, {160.f, y}, {960.f, 82.f},
				selected ? sf::Color(46, 24, 32, 242) : (hovered ? sf::Color(28, 36, 48, 238) : sf::Color(18, 24, 34, 230)),
				selected ? sf::Color(24, 14, 20, 242) : sf::Color(12, 16, 24, 230),
				selected ? skin.trail : sf::Color(72, 92, 102),
				selected ? sf::Color(235, 76, 86) : skin.accent, selected);
			drawText(window, font, "SCROLL " + std::to_string(i + 1) + "  /  " + titles[static_cast<std::size_t>(i)],
				19, {186.f, y + 13.f}, selected ? skin.accent : sf::Color(228, 236, 232));
			drawText(window, font, summaries[static_cast<std::size_t>(i)], 15, {186.f, y + 46.f}, {168, 188, 194});
		}

		// Avatar choice row
		drawText(window, font, "ACTIVE AVATAR (OR TAB TO SWITCH):", 13, {74.f, 514.f}, {255, 220, 140});
		const bool shinobiSel = (avatarClass == AvatarClass::Shinobi);
		const bool marksSel = (avatarClass == AvatarClass::Marksman);

		drawNinjaPanel(window, {74.f, 540.f}, {540.f, 52.f},
			shinobiSel ? sf::Color(32, 62, 68, 240) : sf::Color(18, 24, 34, 230),
			{12, 16, 24, 235}, shinobiSel ? skin.trail : sf::Color(68, 86, 94), skin.accent, shinobiSel);
		drawCenteredText(window, font, "AVATAR 1: SHADOW SHINOBI (KATANA & SHURIKEN)", 14, {344.f, 566.f},
			shinobiSel ? skin.trail : sf::Color(195, 208, 212));

		drawNinjaPanel(window, {666.f, 540.f}, {540.f, 52.f},
			marksSel ? sf::Color(68, 26, 36, 240) : sf::Color(18, 24, 34, 230),
			{12, 16, 24, 235}, marksSel ? sf::Color(255, 165, 130) : sf::Color(68, 86, 94), {240, 82, 92}, marksSel);
		drawCenteredText(window, font, "AVATAR 2: MARKSMAN ASSASSIN (BOW & KUNAI)", 14, {936.f, 566.f},
			marksSel ? sf::Color(255, 196, 145) : sf::Color(195, 208, 212));

		const bool contHover = isHovering(makeRect(450.f, 616.f, 380.f, 48.f));
		drawNinjaPanel(window, {450.f, 616.f}, {380.f, 48.f},
			contHover ? sf::Color(92, 28, 36, 245) : sf::Color(34, 20, 26, 238),
			{16, 12, 18, 240}, contHover ? skin.trail : sf::Color(220, 72, 82), {255, 210, 120}, contHover);
		drawCenteredText(window, font, "CONTINUE WITH SELECTED STORY", 14, {640.f, 640.f}, {255, 224, 152});
	}

	void Game::drawStoryIntro() const
	{
		static const std::array<const char*, 3> titles{{"THE FIRST SHADOW", "BLOOD MOON RISING", "A RONIN REBORN"}};
		static const std::array<const char*, 3> prose{{
			"At the edge of the bamboo forest, a new shinobi takes up the blade.",
			"The Crimson Moon has returned. Your clan's story is not yet over.",
			"The Demon Shogun cages the moon princess. Lirux rides to break her chains."
		}};

		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 215});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		drawNinjaPanel(window, {130.f, 180.f}, {1020.f, 350.f}, {20, 22, 32, 235}, {12, 14, 22, 235},
			skin.accent, {225, 72, 82}, true);
		drawText(window, font, "SCROLL " + std::to_string(storyIndex + 1), 16, {172.f, 214.f}, {245, 96, 102});
		drawShadowText(window, font, titles[static_cast<std::size_t>(storyIndex)], 36, {172.f, 250.f}, {244, 246, 239});
		drawKatanaDivider(window, {172.f, 305.f}, 420.f, skin.accent);
		drawText(window, font, prose[static_cast<std::size_t>(storyIndex)], 19, {172.f, 332.f}, {198, 214, 216});
		drawText(window, font, storyIndex == 2
			? "Fifteen gates stand between Lirux and the Shogun's prisoner."
			: "The journey begins in the Shinobi Sanctuary.", 16, {172.f, 382.f}, {167, 188, 192});
		drawText(window, font, "ENTER / CLICK  -  CONTINUE", 16, {172.f, 468.f}, {255, 221, 152});

		if (storyIndex == 2)
		{
			drawSoftGlow(window, {968.f, 430.f}, 120.f, {255, 150, 200, 30});
			assets.drawPrincessPortrait(window, {968.f, 486.f}, 252.f);
			drawCenteredText(window, font, "PRINCESS OF THE MOONLIT KEEP", 12, {968.f, 500.f}, {255, 200, 222});
		}
	}

	void Game::drawModeSelect() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 215});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		drawCenteredText(window, font, "CHOOSE YOUR PATH", 36, {640.f, 110.f}, {244, 246, 239});
		drawKatanaDivider(window, {440.f, 150.f}, 400.f, {225, 74, 84});

		const sf::FloatRect normalRect = makeRect(90.f, 240.f, 340.f, 240.f);
		const sf::FloatRect nightRect = makeRect(470.f, 240.f, 340.f, 240.f);
		const sf::FloatRect endRect = makeRect(850.f, 240.f, 340.f, 240.f);
		const bool normSel = (modeChoice == 0) || isHovering(normalRect);
		const bool nightSel = (modeChoice == 1) || isHovering(nightRect);
		const bool endSel = (modeChoice == 2) || isHovering(endRect);

		drawNinjaPanel(window, {90.f, 240.f}, {340.f, 240.f},
			normSel ? sf::Color(34, 66, 70, 242) : sf::Color(18, 24, 34, 232), {12, 16, 24, 235},
			normSel ? skin.trail : sf::Color(68, 88, 98), skin.accent, normSel);
		drawCenteredText(window, font, "NORMAL", 26, {260.f, 290.f}, normSel ? skin.accent : sf::Color(225, 233, 228));
		drawCenteredText(window, font, "CAMPAIGN (15 TIERS)", 16, {260.f, 336.f}, {248, 112, 118});
		drawCenteredText(window, font, "Full hearts & Shrine heals", 14, {260.f, 386.f}, {187, 204, 207});
		drawCenteredText(window, font, "Enter Lobby & Shops", 14, {260.f, 416.f}, {165, 195, 198});

		drawNinjaPanel(window, {470.f, 240.f}, {340.f, 240.f},
			nightSel ? sf::Color(86, 28, 36, 242) : sf::Color(18, 24, 34, 232), {14, 10, 16, 235},
			nightSel ? sf::Color(255, 113, 120) : sf::Color(68, 88, 98), {245, 78, 88}, nightSel);
		drawCenteredText(window, font, "NIGHTMARE", 26, {640.f, 290.f}, nightSel ? sf::Color(255, 113, 120) : sf::Color(225, 233, 228));
		drawCenteredText(window, font, "1 HEART  /  2.8x ENEMY HP", 16, {640.f, 336.f}, {255, 113, 120});
		drawCenteredText(window, font, "One hit resets campaign progress", 14, {640.f, 386.f}, {187, 204, 207});
		drawCenteredText(window, font, "For true shadow masters", 14, {640.f, 416.f}, {255, 155, 140});

		drawNinjaPanel(window, {850.f, 240.f}, {340.f, 240.f},
			endSel ? sf::Color(66, 46, 22, 242) : sf::Color(18, 24, 34, 232), {14, 12, 16, 235},
			endSel ? sf::Color(255, 212, 118) : sf::Color(68, 88, 98), {255, 196, 98}, endSel);
		drawCenteredText(window, font, "ENDLESS WAVES", 26, {1020.f, 290.f}, endSel ? sf::Color(255, 214, 120) : sf::Color(225, 233, 228));
		drawCenteredText(window, font, "INFINITE SCALING WAVES", 15, {1020.f, 336.f}, {255, 180, 110});
		drawCenteredText(window, font, "Bosses every 5 waves", 14, {1020.f, 386.f}, {187, 204, 207});
		drawCenteredText(window, font, "BEST WAVE: " + std::to_string(highestWave) + "   |   KILLS: " + std::to_string(totalKills),
			14, {1020.f, 420.f}, {150, 245, 190});

		drawCenteredText(window, font, "CLICK A MODE TO START       ESC  BACK", 14, {640.f, 590.f}, {255, 221, 152});
	}

	void Game::drawCharacterSelect() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 215});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const float t = animClock.getElapsedTime().asSeconds();

		drawCenteredText(window, font, "CHOOSE YOUR CHARACTER", 34, {640.f, 100.f}, {244, 246, 239});
		drawKatanaDivider(window, {440.f, 138.f}, 400.f, skin.accent);

		static const std::array<const char*, 3> names{{"SHADOW SHINOBI", "MARKSMAN ASSASSIN", "MOON PRINCESS"}};
		static const std::array<const char*, 3> roles{{"KATANA & SHURIKEN", "BOW & KUNAI", "ROYAL MAGIC & MOONFIRE"}};

		for (int i = 0; i < 3; ++i)
		{
			const AvatarClass cls = (i == 0) ? AvatarClass::Shinobi
				: (i == 1 ? AvatarClass::Marksman : AvatarClass::Princess);
			const bool locked = (cls == AvatarClass::Princess) && !princessUnlocked;
			const bool selected = (i == charChoice);
			const bool equipped = (avatarClass == cls);
			const float x = 110.f + static_cast<float>(i) * 360.f;
			const float y = 214.f;

			const sf::Color border = locked ? sf::Color(126, 62, 82)
				: (selected ? skin.trail : sf::Color(72, 92, 102));
			drawNinjaPanel(window, {x, y}, {340.f, 382.f},
				selected ? sf::Color(40, 70, 74, 242) : sf::Color(18, 26, 36, 232), {12, 16, 22, 235},
				border, locked ? sf::Color(255, 132, 150) : skin.accent, selected);

			drawCenteredText(window, font, names[static_cast<std::size_t>(i)], 19, {x + 170.f, y + 30.f},
				selected ? skin.trail : sf::Color(232, 240, 235));
			drawCenteredText(window, font, roles[static_cast<std::size_t>(i)], 12, {x + 170.f, y + 54.f}, {176, 194, 200});
			drawKatanaDivider(window, {x + 24.f, y + 74.f}, 150.f, selected ? skin.accent : sf::Color(72, 92, 102));

			const sf::Color previewTint = locked ? sf::Color(96, 88, 112, 220) : sf::Color::White;
			assets.drawAvatar(window, cls, {x + 170.f, y + 272.f}, 1.5f, skinIndex, equippedKatana, equippedBow,
				NinjaAnimState::Idle, t, 1.f, true, previewTint);

			if (locked)
			{
				sf::CircleShape shackle(12.f);
				shackle.setPointCount(24);
				shackle.setOrigin({12.f, 15.f});
				shackle.setPosition({x + 170.f, y + 296.f});
				shackle.setFillColor(sf::Color::Transparent);
				shackle.setOutlineThickness(3.f);
				shackle.setOutlineColor({255, 150, 170});
				window.draw(shackle);

				drawRect(window, {x + 152.f, y + 300.f}, {36.f, 26.f}, {60, 34, 46, 240});
				drawRect(window, {x + 158.f, y + 308.f}, {10.f, 10.f}, {255, 168, 186, 220});

				drawCenteredText(window, font, "LOCKED", 15, {x + 170.f, y + 344.f}, {255, 158, 176});
				drawCenteredText(window, font, "COMPLETE THE STORY", 11, {x + 170.f, y + 364.f}, {214, 176, 190});
			}
			else
			{
				drawCenteredText(window, font, equipped ? "EQUIPPED" : "PRESS ENTER", 13,
					{x + 170.f, y + 352.f}, equipped ? sf::Color(150, 245, 190) : sf::Color(255, 224, 152));
			}
		}

		const bool backHover = isHovering(makeRect(78.f, 630.f, 240.f, 42.f));
		drawNinjaPanel(window, {78.f, 630.f}, {240.f, 42.f},
			backHover ? sf::Color(48, 28, 34, 240) : sf::Color(20, 26, 36, 230), {12, 16, 22, 235},
			backHover ? skin.accent : sf::Color(72, 92, 102), {220, 72, 82}, backHover);
		drawCenteredText(window, font, "BACK TO LOBBY", 13, {198.f, 651.f}, {210, 224, 220});

		drawText(window, font, "A / D  -  BROWSE     ENTER  -  EQUIP     ESC  -  BACK", 13, {360.f, 640.f}, {180, 198, 200});
		drawText(window, font, "OUTFIT: " + std::string(skin.name) + "  -  THE COLORWAY APPLIES TO EVERY CHARACTER", 12,
			{360.f, 662.f}, {160, 178, 190});
		drawSettingsButton(window);
	}

	void Game::drawLobby() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 208});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const WeaponDef& katana = Katanas[static_cast<std::size_t>(equippedKatana)];
		const WeaponDef& bow = Bows[static_cast<std::size_t>(equippedBow)];
		const float t = animClock.getElapsedTime().asSeconds();

		drawShurikenGlyph(window, {92.f, 76.f}, 12.f, t * 40.f, {235, 74, 84});
		drawShadowText(window, font, "SHINOBI SANCTUARY", 36, {118.f, 54.f}, {244, 246, 239});
		const std::string modeName = (gameMode == GameMode::Normal) ? "NORMAL"
			: (gameMode == GameMode::Nightmare ? "NIGHTMARE" : "ENDLESS");
		drawText(window, font,
			"STORY " + std::to_string(storyIndex + 1) + "   |   " + modeName +
			"   |   COINS " + std::to_string(coins) +
			"   |   KILLS " + std::to_string(totalKills) +
			"   |   BEST WAVE " + std::to_string(highestWave),
			14, {82.f, 108.f}, {255, 221, 152});

		// Avatar Quick-Switcher Pill
		const bool swHover = isHovering(makeRect(78.f, 152.f, 440.f, 48.f));
		const std::string avName = (avatarClass == AvatarClass::Shinobi) ? "SHADOW SHINOBI"
			: (avatarClass == AvatarClass::Marksman ? "MARKSMAN ASSASSIN" : "MOON PRINCESS");
		drawNinjaPanel(window, {78.f, 152.f}, {440.f, 48.f},
			swHover ? sf::Color(58, 28, 36, 242) : sf::Color(24, 30, 42, 235), {12, 16, 24, 235},
			swHover ? skin.trail : sf::Color(225, 76, 86), skin.accent, swHover);
		drawCenteredText(window, font, "AVATAR: " + avName + "  (CLICK / TAB TO CHOOSE)", 13, {298.f, 176.f}, {255, 224, 150});

		// Live Avatar Preview on right side of header
		assets.drawAvatar(window, avatarClass, {745.f, 206.f}, 1.25f, skinIndex, equippedKatana, equippedBow,
			NinjaAnimState::Idle, t, 1.f, true);
		drawText(window, font, "KATANA: " + std::string(katana.name), 12, {795.f, 158.f}, katana.glowColor);
		drawText(window, font, "BOW: " + std::string(bow.name), 12, {795.f, 180.f}, bow.glowColor);

		const bool princessActive = (avatarClass == AvatarClass::Princess);
		const std::array<std::string, 6> labels{{
			"DUNGEON MAP", "ENDLESS WAVES",
			princessActive ? "ARMORY (MAGIC USER)" : "WEAPON SHOP",
			"INVENTORY", "SKIN SHOP",
			princessActive ? "ROYAL MAGIC FORGE" : "WEAPON FORGE"
		}};
		const std::array<std::string, 6> details{{
			"Enter the 15 dungeons & bosses (Tier " + std::to_string(unlockedTier) + ")",
			"Survive scaling waves  |  Best: Wave " + std::to_string(highestWave),
			princessActive ? "She wields royal magic - no steel to buy"
				: "Buy new Katanas & Bows for combat",
			"Switch Avatar & equip owned Katanas / Bows / Skins",
			"Unlock 5 shinobi colorways & slash trails",
			princessActive
				? "Royal Focus " + std::to_string(royalFocusLevel) + "/" + std::to_string(MaxUpgradeLevel) +
					"  &  Moon Bloom " + std::to_string(moonBloomLevel) + "/" + std::to_string(MaxUpgradeLevel)
				: "Upgrade Katana (" + std::to_string(swordLevel) + "/" + std::to_string(MaxUpgradeLevel) +
					") & Ranged (" + std::to_string(shurikenLevel) + "/" + std::to_string(MaxUpgradeLevel) + ")"
		}};

		for (int i = 0; i < 6; ++i)
		{
			const float x = 78.f + static_cast<float>(i % 3) * 384.f;
			const float y = 230.f + static_cast<float>(i / 3) * 182.f;
			const sf::FloatRect cardRect = makeRect(x, y, 356.f, 156.f);
			const bool selected = (i == lobbyChoice) || isHovering(cardRect);
			const bool armoryLocked = (princessActive && i == 2);
			const sf::Color topCol = (i == 1)
				? (selected ? sf::Color(74, 34, 24, 242) : sf::Color(30, 20, 22, 232))
				: (selected ? sf::Color(38, 66, 70, 242) : sf::Color(18, 26, 36, 232));
			drawNinjaPanel(window, {x, y}, {356.f, 156.f}, topCol, {12, 16, 22, 235},
				selected ? skin.trail : sf::Color(72, 92, 102),
				(i == 1) ? sf::Color(255, 184, 96) : sf::Color(232, 76, 86), selected);
			drawText(window, font, labels[static_cast<std::size_t>(i)], 20, {x + 22.f, y + 32.f},
				armoryLocked ? sf::Color(138, 148, 158)
				: (selected ? ((i == 1) ? sf::Color(255, 214, 120) : skin.trail) : sf::Color(232, 240, 235)));
			drawKatanaDivider(window, {x + 22.f, y + 66.f}, 145.f, selected ? skin.accent : sf::Color(72, 92, 102));
			drawText(window, font, details[static_cast<std::size_t>(i)], 13, {x + 22.f, y + 88.f}, {178, 196, 202});
		}

		const bool backHover = isHovering(makeRect(78.f, 616.f, 240.f, 40.f));
		drawNinjaPanel(window, {78.f, 616.f}, {240.f, 40.f},
			backHover ? sf::Color(48, 28, 34, 240) : sf::Color(20, 26, 36, 230), {12, 16, 22, 235},
			backHover ? skin.accent : sf::Color(72, 92, 102), {220, 72, 82}, backHover);
		drawCenteredText(window, font, "STORY & MODE SELECT", 13, {198.f, 636.f}, {210, 224, 220});

		drawText(window, font, "OUTFIT: " + std::string(skin.name) + "   |   CLICK ANY CARD OR PRESS ENTER",
			14, {360.f, 626.f}, {180, 198, 200});
		drawSettingsButton(window);
		if (saveWarning)
		{
			drawCenteredText(window, font, "SAVE FAILED - CHECK FOLDER PERMISSIONS", 12, {640.f, 682.f}, {255, 133, 119});
		}
	}

	void Game::drawMap() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 212});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		drawShadowText(window, font, "DUNGEON MAP", 36, {68.f, 48.f}, {244, 246, 239});
		drawText(window, font, "SELECT TIER  /  DEFEAT EACH GATEKEEPER TO UNLOCK THE NEXT", 14, {72.f, 98.f}, {164, 184, 190});

		for (int i = 0; i < 15; ++i)
		{
			const float x = 102.f + static_cast<float>(i % 5) * 226.f;
			const float y = 172.f + static_cast<float>(i / 5) * 130.f;
			const sf::FloatRect nodeRect = makeRect(x, y, 196.f, 94.f);
			const bool unlocked = (i + 1 <= unlockedTier);
			const bool selected = (i + 1 == tier);
			const bool hovered = unlocked && isHovering(nodeRect);

			drawNinjaPanel(window, {x, y}, {196.f, 94.f},
				selected ? sf::Color(46, 78, 76, 242) : (hovered ? sf::Color(30, 46, 58, 236) : sf::Color(18, 26, 36, 232)),
				{12, 16, 22, 235},
				selected ? skin.trail : sf::Color(66, 88, 98),
				((i + 1) % 5 == 0) ? sf::Color(240, 82, 92) : skin.accent, selected);
			drawText(window, font, unlocked ? ("TIER " + std::to_string(i + 1)) : "LOCKED", 12, {x + 14.f, y + 14.f},
				unlocked ? skin.accent : sf::Color(106, 120, 126));
			drawText(window, font, unlocked ? Themes[static_cast<std::size_t>(i)].name : "???", 13, {x + 14.f, y + 43.f},
				unlocked ? sf::Color(232, 240, 234) : sf::Color(106, 120, 126));
			if ((i + 1) % 5 == 0 && unlocked)
			{
				drawText(window, font, "BOSS", 10, {x + 145.f, y + 14.f}, {255, 145, 125});
			}
		}

		const bool backHover = isHovering(makeRect(70.f, 575.f, 190.f, 50.f));
		drawNinjaPanel(window, {70.f, 575.f}, {190.f, 50.f},
			backHover ? sf::Color(36, 58, 68, 242) : sf::Color(20, 30, 40, 235), {12, 16, 22, 235},
			backHover ? skin.accent : sf::Color(72, 98, 106), skin.accent, backHover);
		drawCenteredText(window, font, "BACK TO LOBBY", 14, {165.f, 600.f}, {210, 224, 220});

		const bool enterHover = isHovering(makeRect(930.f, 575.f, 280.f, 50.f));
		drawNinjaPanel(window, {930.f, 575.f}, {280.f, 50.f},
			enterHover ? sf::Color(92, 28, 36, 245) : sf::Color(46, 24, 30, 242), {16, 12, 18, 242},
			enterHover ? skin.trail : sf::Color(230, 76, 86), {255, 210, 120}, enterHover);
		drawCenteredText(window, font, "ENTER DUNGEON", 16, {1070.f, 600.f}, {255, 224, 152});

		drawCenteredText(window, font, "CLICK A TIER TO SELECT   |   ENTER TO DEPLOY", 13, {595.f, 600.f}, {255, 221, 152});
		drawText(window, font, "COINS  " + std::to_string(coins) + "       OUTFIT  " + skin.name, 13, {72.f, 663.f}, {167, 188, 192});
	}

	void Game::drawWeaponShop() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 215});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const bool magicUser = (avatarClass == AvatarClass::Princess);
		drawShadowText(window, font, magicUser ? "ROYAL MAGIC - NO ARMORY" : "SHINOBI WEAPON ARMORY",
			34, {74.f, 44.f}, {244, 246, 239});
		drawText(window, font, magicUser
			? "THE PRINCESS NEVER TOUCHES STEEL - HER POWER COMES FROM THE FORGE"
			: "COINS  " + std::to_string(coins) + "     |     BUY KATANAS & BOWS FOR COMBAT",
			15, {74.f, 92.f}, {255, 221, 152});

		if (magicUser)
		{
			drawNinjaPanel(window, {180.f, 210.f}, {920.f, 190.f}, {34, 30, 60, 238}, {14, 12, 26, 240},
				royal::Magic, royal::MagicBright, true);
			drawCrownGlyph(window, {640.f, 272.f}, 54.f,
				{royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b, 205});
			drawCenteredText(window, font, "MAGIC USERS DO NOT VISIT THE ARMORY", 20, {640.f, 328.f}, royal::MagicBright);
			drawCenteredText(window, font,
				"ROYAL FOCUS " + std::to_string(royalFocusLevel) + "/" + std::to_string(MaxUpgradeLevel) +
				"    |    MOON BLOOM " + std::to_string(moonBloomLevel) + "/" + std::to_string(MaxUpgradeLevel),
				15, {640.f, 360.f}, {206, 212, 232});

			const bool magicBackHover = isHovering(makeRect(505.f, 622.f, 270.f, 44.f));
			drawNinjaPanel(window, {505.f, 622.f}, {270.f, 44.f},
				magicBackHover ? sf::Color(36, 58, 68, 245) : sf::Color(20, 30, 40, 235), {12, 16, 22, 235},
				magicBackHover ? skin.accent : sf::Color(72, 98, 106), skin.accent, magicBackHover);
			drawCenteredText(window, font, "RETURN TO LOBBY", 13, {640.f, 644.f}, {255, 221, 152});
			return;
		}

		// Tabs: Katana Shop & Bow Shop
		const bool kTab = (shopTab == 0);
		drawNinjaPanel(window, {74.f, 134.f}, {210.f, 42.f},
			kTab ? sf::Color(68, 28, 34, 242) : sf::Color(20, 26, 36, 230), {12, 16, 22, 235},
			kTab ? sf::Color(255, 190, 120) : sf::Color(68, 86, 94), {240, 82, 92}, kTab);
		drawCenteredText(window, font, "KATANA SHOP", 15, {179.f, 155.f}, kTab ? sf::Color(255, 220, 145) : sf::Color(180, 196, 200));

		drawNinjaPanel(window, {300.f, 134.f}, {210.f, 42.f},
			!kTab ? sf::Color(32, 62, 68, 242) : sf::Color(20, 26, 36, 230), {12, 16, 22, 235},
			!kTab ? skin.trail : sf::Color(68, 86, 94), skin.accent, !kTab);
		drawCenteredText(window, font, "BOW SHOP", 15, {405.f, 155.f}, !kTab ? skin.trail : sf::Color(180, 196, 200));

		const auto& catalog = (shopTab == 0) ? Katanas : Bows;
		const auto& ownedArr = (shopTab == 0) ? ownedKatanas : ownedBows;
		const int equippedIdx = (shopTab == 0) ? equippedKatana : equippedBow;

		for (int i = 0; i < 5; ++i)
		{
			const float x = 74.f + static_cast<float>(i) * 230.f;
			const auto idx = static_cast<std::size_t>(i);
			const WeaponDef& w = catalog[idx];
			const bool selected = (i == shopWeaponIndex) || isHovering(makeRect(x, 200.f, 212.f, 240.f));
			const bool owned = ownedArr[idx];
			const bool eq = (equippedIdx == i);

			drawNinjaPanel(window, {x, 200.f}, {212.f, 240.f},
				selected ? sf::Color(36, 48, 60, 242) : sf::Color(18, 24, 34, 232), {12, 15, 22, 238},
				selected ? w.glowColor : sf::Color(66, 86, 94), w.bladeColor, selected);

			if (shopTab == 0) drawKatanaIcon(window, {x + 106.f, 265.f}, 1.35f, w);
			else drawBowIcon(window, {x + 106.f, 265.f}, 1.35f, w);

			drawCenteredText(window, font, w.name, 13, {x + 106.f, 332.f}, w.glowColor);
			drawCenteredText(window, font, "DMG " + formatMult(w.damageMult) + "   SPD " + formatMult(w.speedMult),
				12, {x + 106.f, 360.f}, {210, 224, 224});

			const std::string status = eq ? "EQUIPPED" : (owned ? "OWNED" : (std::to_string(w.cost) + " COINS"));
			drawCenteredText(window, font, status, 13, {x + 106.f, 408.f},
				eq ? sf::Color(150, 255, 185) : (owned ? skin.accent : sf::Color(255, 218, 128)));
		}

		// Selected Weapon Detail Bar
		const auto selIdx = static_cast<std::size_t>(shopWeaponIndex);
		const WeaponDef& sel = catalog[selIdx];
		drawNinjaPanel(window, {74.f, 456.f}, {1132.f, 68.f}, {20, 26, 36, 232}, {12, 16, 24, 235},
			sel.glowColor, sel.bladeColor, true);
		drawText(window, font, std::string(sel.name) + "   |   " + sel.perk, 16, {100.f, 478.f}, {238, 244, 242});

		const bool owned = ownedArr[selIdx];
		const bool eq = (equippedIdx == shopWeaponIndex);
		std::string btnLabel = eq ? "CURRENTLY EQUIPPED" : (owned ? "EQUIP WEAPON" : ("BUY FOR " + std::to_string(sel.cost) + " COINS"));
		if (!owned && coins < sel.cost) btnLabel += "  (INSUFFICIENT COINS)";

		const bool actHover = isHovering(makeRect(350.f, 540.f, 580.f, 50.f));
		drawNinjaPanel(window, {350.f, 540.f}, {580.f, 50.f},
			actHover ? sf::Color(86, 30, 38, 245) : sf::Color(36, 22, 28, 238), {14, 12, 18, 240},
			actHover ? sel.glowColor : sel.bladeColor, {255, 210, 120}, actHover);
		drawCenteredText(window, font, btnLabel, 16, {640.f, 565.f}, owned ? sel.glowColor : sf::Color(255, 224, 152));

		const bool backHover = isHovering(makeRect(505.f, 622.f, 270.f, 44.f));
		drawNinjaPanel(window, {505.f, 622.f}, {270.f, 44.f},
			backHover ? sf::Color(36, 58, 68, 245) : sf::Color(20, 30, 40, 235), {12, 16, 22, 235},
			backHover ? skin.accent : sf::Color(72, 98, 106), skin.accent, backHover);
		drawCenteredText(window, font, "RETURN TO LOBBY", 13, {640.f, 644.f}, {255, 221, 152});
	}

	void Game::drawInventory() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 215});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const WeaponDef& katana = Katanas[static_cast<std::size_t>(equippedKatana)];
		const WeaponDef& bow = Bows[static_cast<std::size_t>(equippedBow)];
		const float t = animClock.getElapsedTime().asSeconds();

		drawShadowText(window, font, "SHINOBI INVENTORY", 34, {74.f, 44.f}, {244, 246, 239});
		drawText(window, font, "SWITCH AVATAR & EQUIP YOUR KATANAS, BOWS, AND OUTFITS", 14, {74.f, 92.f}, {175, 195, 200});

		// Left: Avatar Switcher + Showcase Card
		const bool swHover = isHovering(makeRect(74.f, 152.f, 360.f, 52.f));
		const std::string avLabel = (avatarClass == AvatarClass::Shinobi) ? "AVATAR: SHADOW SHINOBI"
			: (avatarClass == AvatarClass::Marksman ? "AVATAR: MARKSMAN ASSASSIN" : "AVATAR: MOON PRINCESS");
		drawNinjaPanel(window, {74.f, 152.f}, {360.f, 52.f},
			swHover ? sf::Color(86, 30, 38, 242) : sf::Color(42, 22, 28, 238), {14, 12, 18, 240},
			swHover ? skin.trail : sf::Color(235, 82, 92), {255, 210, 120}, swHover);
		drawCenteredText(window, font, avLabel + "  [SWITCH]", 13, {254.f, 178.f}, {255, 224, 152});

		drawNinjaPanel(window, {74.f, 216.f}, {360.f, 384.f}, {18, 24, 34, 236}, {10, 14, 22, 238},
			skin.accent, {225, 72, 82}, true);
		drawGlow(window, {254.f, 322.f}, 85.f, {skin.accent.r, skin.accent.g, skin.accent.b, 42});
		assets.drawAvatar(window, avatarClass, {254.f, 396.f}, 2.0f, skinIndex, equippedKatana, equippedBow,
			NinjaAnimState::Idle, t, 1.f, true);

		drawCenteredText(window, font, (avatarClass == AvatarClass::Shinobi) ? "KATANA VANGUARD"
			: (avatarClass == AvatarClass::Marksman ? "PHANTOM ARCHER" : "ROYAL MOON MAGE"),
			15, {254.f, 434.f}, skin.trail);
		drawKatanaDivider(window, {110.f, 460.f}, 275.f, skin.accent);

		if (avatarClass == AvatarClass::Princess)
		{
			drawCrownGlyph(window, {124.f, 500.f}, 26.f,
				{royal::MagicBright.r, royal::MagicBright.g, royal::MagicBright.b, 210});
			drawText(window, font, "MAGIC: MOONFIRE ORB", 12, {168.f, 496.f}, royal::MagicBright);
			drawText(window, font, "ROYAL FOCUS " + std::to_string(royalFocusLevel) + "/" + std::to_string(MaxUpgradeLevel),
				12, {168.f, 534.f}, {204, 214, 232});
			drawText(window, font, "MOON BLOOM " + std::to_string(moonBloomLevel) + "/" + std::to_string(MaxUpgradeLevel),
				12, {168.f, 566.f}, {204, 214, 232});
		}
		else
		{
			drawKatanaIcon(window, {124.f, 504.f}, 0.85f, katana);
			drawText(window, font, "KATANA: " + std::string(katana.name), 12, {168.f, 496.f}, katana.glowColor);
			drawBowIcon(window, {124.f, 556.f}, 0.85f, bow);
			drawText(window, font, "BOW: " + std::string(bow.name), 12, {168.f, 548.f}, bow.glowColor);
		}

		// Right: Category Tabs
		const std::array<const char*, 3> tabs{{"KATANAS", "BOWS", "SKINS"}};
		for (int i = 0; i < 3; ++i)
		{
			const float tx = 470.f + static_cast<float>(i) * 236.f;
			const bool act = (invTab == i);
			drawNinjaPanel(window, {tx, 152.f}, {220.f, 44.f},
				act ? sf::Color(46, 76, 78, 242) : sf::Color(18, 24, 34, 232), {12, 16, 22, 235},
				act ? skin.trail : sf::Color(68, 86, 94), {232, 76, 86}, act);
			drawCenteredText(window, font, tabs[static_cast<std::size_t>(i)], 15, {tx + 110.f, 174.f},
				act ? skin.trail : sf::Color(185, 202, 206));
		}

		// Right: Owned Items List
		for (int i = 0; i < 5; ++i)
		{
			const float y = 216.f + static_cast<float>(i) * 76.f;
			const auto idx = static_cast<std::size_t>(i);
			const bool hover = isHovering(makeRect(470.f, y, 736.f, 66.f));

			bool owned = false;
			bool equipped = false;
			std::string title;
			std::string desc;
			sf::Color accent = skin.accent;

			if (invTab == 0)
			{
				owned = ownedKatanas[idx];
				equipped = (equippedKatana == i);
				title = Katanas[idx].name;
				desc = std::string("DMG ") + formatMult(Katanas[idx].damageMult) + "  |  " + Katanas[idx].perk;
				accent = Katanas[idx].glowColor;
			}
			else if (invTab == 1)
			{
				owned = ownedBows[idx];
				equipped = (equippedBow == i);
				title = Bows[idx].name;
				desc = std::string("DMG ") + formatMult(Bows[idx].damageMult) + "  |  " + Bows[idx].perk;
				accent = Bows[idx].glowColor;
			}
			else
			{
				owned = ownedSkins[idx];
				equipped = (skinIndex == i);
				title = Skins[idx].name;
				desc = Skins[idx].subtitle;
				accent = Skins[idx].accent;
			}

			drawNinjaPanel(window, {470.f, y}, {736.f, 66.f},
				equipped ? sf::Color(36, 66, 68, 242) : (hover && owned ? sf::Color(28, 38, 50, 238) : sf::Color(18, 24, 34, 228)),
				{10, 14, 22, 235},
				equipped ? accent : sf::Color(64, 82, 92), accent, equipped);

			if (invTab == 0) drawKatanaIcon(window, {512.f, y + 33.f}, 0.72f, Katanas[idx]);
			else if (invTab == 1) drawBowIcon(window, {512.f, y + 33.f}, 0.72f, Bows[idx]);
			else
			{
				sf::CircleShape sw(14.f);
				sw.setOrigin({14.f, 14.f});
				sw.setPosition({512.f, y + 33.f});
				sw.setFillColor(Skins[idx].suit);
				sw.setOutlineThickness(2.5f);
				sw.setOutlineColor(Skins[idx].accent);
				window.draw(sw);
			}

			drawText(window, font, title, 16, {554.f, y + 11.f}, owned ? accent : sf::Color(110, 122, 128));
			drawText(window, font, desc, 12, {554.f, y + 36.f}, owned ? sf::Color(192, 208, 210) : sf::Color(92, 104, 110));
			drawText(window, font, equipped ? "EQUIPPED" : (owned ? "CLICK TO EQUIP" : "LOCKED (SHOP)"),
				13, {1055.f, y + 24.f},
				equipped ? sf::Color(150, 255, 185) : (owned ? sf::Color(255, 220, 130) : sf::Color(120, 128, 135)));
		}

		const bool backHover = isHovering(makeRect(74.f, 616.f, 360.f, 46.f));
		drawNinjaPanel(window, {74.f, 616.f}, {360.f, 46.f},
			backHover ? sf::Color(36, 58, 68, 245) : sf::Color(20, 30, 40, 235), {12, 16, 22, 235},
			backHover ? skin.accent : sf::Color(72, 98, 106), skin.accent, backHover);
		drawCenteredText(window, font, "RETURN TO LOBBY", 14, {254.f, 639.f}, {255, 221, 152});
	}

	void Game::drawSkinShop() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 212});

		const Skin& preview = Skins[static_cast<std::size_t>(shopSkinIndex)];
		const float t = animClock.getElapsedTime().asSeconds();

		drawShadowText(window, font, "SKIN SHOP", 36, {74.f, 58.f}, {244, 246, 239});
		drawText(window, font, "NINJA COINS  " + std::to_string(coins), 16, {76.f, 108.f}, {255, 221, 152});

		drawGlow(window, {640.f, 270.f}, 115.f, {preview.accent.r, preview.accent.g, preview.accent.b, 48});
		assets.drawAvatar(window, avatarClass, {640.f, 345.f}, 2.2f, shopSkinIndex, equippedKatana, equippedBow,
			NinjaAnimState::Idle, t, 1.f, true);

		drawCenteredText(window, font, preview.name, 26, {640.f, 384.f}, preview.accent);
		drawCenteredText(window, font, preview.subtitle, 14, {640.f, 412.f}, {175, 195, 198});

		const bool owned = ownedSkins[static_cast<std::size_t>(shopSkinIndex)];
		const int cost = 100 + shopSkinIndex * 75;
		std::string action = owned ? (skinIndex == shopSkinIndex ? "EQUIPPED" : "EQUIP SKIN") : ("BUY FOR " + std::to_string(cost) + " COINS");
		if (!owned && coins < cost) action += "  (NEED MORE COINS)";

		const bool actHover = isHovering(makeRect(350.f, 444.f, 580.f, 48.f));
		drawNinjaPanel(window, {350.f, 444.f}, {580.f, 48.f},
			actHover ? sf::Color(40, 72, 78, 245) : sf::Color(20, 34, 44, 235), {12, 16, 22, 238},
			actHover ? preview.trail : preview.accent, {230, 76, 86}, actHover);
		drawCenteredText(window, font, action, 17, {640.f, 468.f}, owned ? preview.accent : sf::Color(255, 221, 152));

		for (int i = 0; i < static_cast<int>(Skins.size()); ++i)
		{
			const float x = 270.f + static_cast<float>(i) * 145.f;
			const bool sel = (i == shopSkinIndex) || isHovering(makeRect(x, 545.f, 110.f, 44.f));
			drawNinjaPanel(window, {x, 545.f}, {110.f, 44.f},
				sel ? sf::Color(44, 76, 78, 240) : sf::Color(20, 30, 40, 230), {12, 16, 22, 235},
				sel ? Skins[static_cast<std::size_t>(i)].accent : sf::Color(68, 88, 96),
				Skins[static_cast<std::size_t>(i)].accent, sel);
			drawCenteredText(window, font, ownedSkins[static_cast<std::size_t>(i)] ? "OWNED" : std::to_string(100 + i * 75),
				13, {x + 55.f, 567.f}, Skins[static_cast<std::size_t>(i)].accent);
		}

		const bool backHover = isHovering(makeRect(505.f, 625.f, 270.f, 42.f));
		drawNinjaPanel(window, {505.f, 625.f}, {270.f, 42.f},
			backHover ? sf::Color(36, 58, 68, 245) : sf::Color(20, 30, 40, 235), {12, 16, 22, 235},
			backHover ? preview.accent : sf::Color(72, 98, 106), preview.accent, backHover);
		drawCenteredText(window, font, "RETURN TO LOBBY", 13, {640.f, 646.f}, {255, 221, 152});
	}

	void Game::drawForge() const
	{
		drawScenery();
		drawWeather();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 212});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const bool princessForge = (avatarClass == AvatarClass::Princess);
		const std::array<const char*, 2> titles = princessForge
			? std::array<const char*, 2>{{"ROYAL FOCUS (MOONFIRE ORB)", "MOON BLOOM (ULTIMATE AURA)"}}
			: std::array<const char*, 2>{{"MELEE MASTERY (KATANA & KUNAI SWEEP)", "RANGED MASTERY (BOW & SHURIKEN)"}};
		const std::array<const char*, 2> notes = princessForge
			? std::array<const char*, 2>{{"DAMAGE, PIERCE AND A FASTER CAST", "BLOOM POWER AND A LONGER x2 AURA"}}
			: std::array<const char*, 2>{{"SWING DAMAGE AND THE KUNAI SWEEP", "SHOT DAMAGE AND AMMO RECHARGE"}};
		const sf::Color magicEdge = princessForge ? royal::Magic : sf::Color(66, 87, 94);
		const sf::Color magicFill = princessForge ? royal::MagicBright : skin.accent;

		drawShadowText(window, font, princessForge ? "ROYAL MAGIC FORGE" : "WEAPON UPGRADE FORGE",
			36, {74.f, 58.f}, {244, 246, 239});
		drawText(window, font, "NINJA COINS  " + std::to_string(coins), 16, {76.f, 108.f}, {255, 221, 152});
		drawText(window, font, princessForge
			? "SHE CHANNELS MOONLIGHT - NO KATANAS, NO BOWS, ONLY MAGIC"
			: "TEN LEVELS PER TRACK - EACH ONE COSTS MORE THAN THE LAST",
			13, {76.f, 134.f}, {168, 188, 194});

		for (int i = 0; i < 2; ++i)
		{
			const int level = princessForge ? (i == 0 ? royalFocusLevel : moonBloomLevel)
				: (i == 0 ? swordLevel : shurikenLevel);
			const int cost = upgradeCost(level);
			const float y = 220.f + static_cast<float>(i) * 140.f;
			const bool selected = (i == forgeChoice) || isHovering(makeRect(180.f, y, 920.f, 104.f));

			drawNinjaPanel(window, {180.f, y}, {920.f, 104.f},
				selected ? (princessForge ? sf::Color(46, 40, 80, 242) : sf::Color(40, 74, 76, 240))
					: sf::Color(18, 26, 36, 230),
				{12, 16, 22, 235}, selected ? magicEdge : sf::Color(66, 87, 94), {230, 76, 86}, selected);
			drawText(window, font, titles[static_cast<std::size_t>(i)], 18, {212.f, y + 12.f},
				selected ? (princessForge ? royal::MagicBright : skin.accent) : sf::Color(231, 238, 233));
			drawText(window, font, notes[static_cast<std::size_t>(i)], 12, {212.f, y + 36.f}, {168, 186, 192});

			for (int p = 0; p < MaxUpgradeLevel; ++p)
			{
				drawRect(window, {212.f + static_cast<float>(p) * 28.f, y + 66.f}, {22.f, 10.f},
					p < level ? magicFill : sf::Color(46, 60, 68));
			}
			drawText(window, font, "LVL " + std::to_string(level) + "/" + std::to_string(MaxUpgradeLevel),
				14, {512.f, y + 62.f}, {182, 200, 202});

			drawText(window, font, level >= MaxUpgradeLevel ? "MAX LEVEL" : ("UPGRADE  " + std::to_string(cost) + " COINS"),
				16, {815.f, y + 44.f}, level >= MaxUpgradeLevel ? sf::Color(156, 220, 175) : sf::Color(255, 221, 152));
		}

		drawCenteredText(window, font, "ENTER / CLICK A ROW TO UPGRADE       ESC  BACK", 13, {640.f, 512.f},
			{176, 194, 198});

		const bool backHover = isHovering(makeRect(505.f, 550.f, 270.f, 42.f));
		drawNinjaPanel(window, {505.f, 550.f}, {270.f, 42.f},
			backHover ? sf::Color(36, 58, 68, 245) : sf::Color(20, 30, 40, 235), {12, 16, 22, 235},
			backHover ? skin.accent : sf::Color(72, 98, 106), skin.accent, backHover);
		drawCenteredText(window, font, "RETURN TO LOBBY", 13, {640.f, 571.f}, {255, 221, 152});
	}

	void Game::drawSettings() const
	{
		drawScenery();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 228});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		drawCenteredText(window, font, "SETTINGS", 38, {640.f, 122.f}, {244, 246, 239});
		drawKatanaDivider(window, {440.f, 160.f}, 400.f, {225, 74, 84});

		const std::array<std::string, 6> rows{{
			"RESUME",
			std::string("SFX  ") + (audio.isSfxEnabled() ? "ON" : "OFF"),
			std::string("MUSIC  ") + (audio.isMusicEnabled() ? "ON" : "OFF"),
			std::string("SCREEN  ") + (fullscreen ? "FULLSCREEN" : "WINDOWED"),
			"CONTROLS",
			"BACK TO LOBBY"
		}};

		for (int i = 0; i < static_cast<int>(rows.size()); ++i)
		{
			const float y = 172.f + static_cast<float>(i) * 62.f;
			const bool selected = (settingsChoice == i) || isHovering(makeRect(390.f, y, 500.f, 52.f));
			drawNinjaPanel(window, {390.f, y}, {500.f, 52.f},
				selected ? sf::Color(40, 74, 76, 242) : sf::Color(18, 26, 36, 232), {12, 16, 22, 235},
				selected ? skin.trail : sf::Color(66, 87, 94), {230, 76, 86}, selected);
			drawCenteredText(window, font, rows[static_cast<std::size_t>(i)], 18, {640.f, y + 26.f},
				selected ? skin.accent : sf::Color(231, 238, 233));
		}

		drawCenteredText(window, font, "CLICK A ROW TO CHANGE IT      F11  FULLSCREEN      ESC / P  RESUME",
			14, {640.f, 576.f}, {255, 221, 152});
		drawCenteredText(window, font, "OPEN CONTROLS FOR EVERY KEYBIND", 12, {640.f, 602.f}, {178, 198, 200});
	}

	void Game::drawControls() const
	{
		drawScenery();
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {8, 12, 20, 228});

		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		drawCenteredText(window, font, "CONTROLS", 38, {640.f, 100.f}, {244, 246, 239});
		drawKatanaDivider(window, {440.f, 138.f}, 400.f, skin.accent);

		// Mirrors the real input code: A/D-arrows, Space/W, S/Down, Shift/K,
		// M1/J, M2/L, F, E, P/Esc, F11, Tab, Enter.
		struct BindingRow
		{
			const char* keys;
			const char* label;
		};
		static const std::array<BindingRow, 6> moveRows{{
			{"A / D  or  LEFT / RIGHT", "MOVE"},
			{"SPACE / W", "JUMP  -  PRESS AGAIN FOR A DOUBLE JUMP"},
			{"S / DOWN", "CROUCH  -  DOWN + JUMP DROPS THROUGH"},
			{"SHIFT / K", "DASH"},
			{"MOUSE 1 / J", "PRIMARY ATTACK"},
			{"MOUSE 2 / L", "SECONDARY ATTACK"}
		}};
		static const std::array<BindingRow, 6> systemRows{{
			{"F", "PARRY / GUARD"},
			{"E", "ULTIMATE  -  FIRES AT 100%"},
			{"P / ESC", "PAUSE / SETTINGS"},
			{"F11", "FULLSCREEN ON / OFF"},
			{"TAB", "SWITCH AVATAR IN MENUS"},
			{"ENTER / CLICK", "CONFIRM  -  ESC BACK"}
		}};

		const auto drawColumn = [&](const std::array<BindingRow, 6>& bindings, float x)
		{
			for (int i = 0; i < static_cast<int>(bindings.size()); ++i)
			{
				const float y = 172.f + static_cast<float>(i) * 60.f;
				drawNinjaPanel(window, {x, y}, {196.f, 36.f}, {26, 34, 46, 235}, {12, 16, 22, 235},
					skin.trail, skin.accent, false);
				drawCenteredText(window, font, bindings[static_cast<std::size_t>(i)].keys, 12,
					{x + 98.f, y + 18.f}, {255, 232, 180});
				drawText(window, font, bindings[static_cast<std::size_t>(i)].label, 13,
					{x + 210.f, y + 9.f}, {214, 228, 230});
			}
		};
		drawColumn(moveRows, 90.f);
		drawColumn(systemRows, 664.f);

		const bool backHover = isHovering(makeRect(78.f, 630.f, 220.f, 40.f));
		drawNinjaPanel(window, {78.f, 630.f}, {220.f, 40.f},
			backHover ? sf::Color(48, 28, 34, 240) : sf::Color(20, 26, 36, 230), {12, 16, 22, 235},
			backHover ? skin.accent : sf::Color(72, 92, 102), {220, 72, 82}, backHover);
		drawCenteredText(window, font, "BACK", 13, {188.f, 650.f}, {210, 224, 220});
		drawText(window, font, "A / D  -  BROWSE MENUS      ENTER  -  CONFIRM      ESC  -  BACK", 13,
			{330.f, 644.f}, {180, 198, 200});
	}

	void Game::drawLevelComplete() const
	{
		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const bool hasNextLevel = (tier < 15);
		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {7, 11, 18, 222});

		drawNinjaPanel(window, {240.f, 210.f}, {800.f, 345.f}, {18, 22, 34, 240}, {10, 14, 22, 242},
			skin.accent, {230, 76, 86}, true);
		drawCenteredText(window, font, tier == 15 ? "THE SHOGUN IS DEFEATED" : "DUNGEON CLEARED", 38, {640.f, 272.f}, {244, 246, 239});
		drawCenteredText(window, font,
			"TIER " + std::to_string(tier) + " COMPLETE   |   KILLS " + std::to_string(runKills) +
			"   |   +" + std::to_string(tier * 5) + " BONUS COINS",
			16, {640.f, 336.f}, {255, 221, 152});

		const bool nextSel = (completionChoice == 0 && hasNextLevel) || (hasNextLevel && isHovering(makeRect(285.f, 405.f, 340.f, 64.f)));
		const bool lobbySel = (completionChoice == 1) || isHovering(makeRect(655.f, 405.f, 340.f, 64.f));

		drawNinjaPanel(window, {285.f, 405.f}, {340.f, 64.f},
			hasNextLevel ? (nextSel ? sf::Color(46, 86, 84, 245) : sf::Color(20, 30, 40, 235)) : sf::Color(31, 37, 43, 200),
			{12, 16, 22, 235}, nextSel ? skin.trail : sf::Color(66, 87, 94), skin.accent, nextSel);
		drawNinjaPanel(window, {655.f, 405.f}, {340.f, 64.f},
			lobbySel ? sf::Color(46, 86, 84, 245) : sf::Color(20, 30, 40, 235),
			{12, 16, 22, 235}, lobbySel ? skin.trail : sf::Color(66, 87, 94), {230, 76, 86}, lobbySel);

		drawCenteredText(window, font, hasNextLevel ? "NEXT LEVEL" : "ALL TIERS CLEARED", 18, {455.f, 437.f},
			hasNextLevel ? skin.accent : sf::Color(145, 158, 162));
		drawCenteredText(window, font, "BACK TO LOBBY", 18, {825.f, 437.f}, skin.accent);
		drawCenteredText(window, font, "A / D  SELECT       ENTER  CONFIRM       CLICK  CHOICE", 13, {640.f, 512.f}, {174, 193, 196});
	}

	void Game::drawPrincessCage() const
	{
		const float t = animClock.getElapsedTime().asSeconds();
		const float cx = PrincessCageX;
		const float cageW = 116.f;
		const float cageH = 138.f;
		const float left = cx - cageW * 0.5f;
		const float bottom = GroundY + 2.f;
		const float top = bottom - cageH;
		const bool freed = rescuePhase >= 2;
		const float breakT = freed ? std::clamp((rescueTimer - 1.05f) / 0.45f, 0.f, 1.f) : 0.f;
		const float warm = 0.86f + 0.14f * std::sin(t * 2.6f);
		const auto frameAlpha = static_cast<std::uint8_t>(255.f * (1.f - breakT));

		// Torches flank the cage, the way the rescue artwork frames it.
		assets.drawTorch(window, {cx - 112.f, GroundY + 6.f}, t);
		assets.drawTorch(window, {cx + 112.f, GroundY + 6.f}, t);

		sf::CircleShape cageShadow(62.f);
		cageShadow.setScale({1.f, 0.16f});
		cageShadow.setOrigin({62.f, 62.f});
		cageShadow.setPosition({cx, GroundY + 2.f});
		cageShadow.setFillColor({0, 0, 0, static_cast<std::uint8_t>(110.f * (1.f - breakT))});
		window.draw(cageShadow);

		if (!freed)
		{
			drawSoftGlow(window, {cx, GroundY - 70.f}, 100.f * warm, {255, 124, 184, 46});
			const float breathe = std::sin(t * 1.8f) * 1.6f;
			assets.drawPrincess(window, {cx, bottom - 4.f + breathe}, 118.f, false, true);
		}
		else
		{
			const float pop = std::clamp((rescueTimer - 1.05f) / 0.55f, 0.f, 1.f);
			drawSoftGlow(window, {cx + 6.f, GroundY - 84.f}, 132.f, {255, 184, 224, 58});
			drawSoftGlow(window, {cx + 6.f, GroundY - 122.f}, 78.f * pop, {255, 240, 252, 72});
			assets.drawPrincess(window, {cx + 6.f, GroundY + 2.f}, 142.f + pop * 8.f, true, true);
		}

		// Iron bars: they rattle before the lock breaks, then spring apart.
		for (int i = 0; i < 6; ++i)
		{
			const float bx = left + 8.f + static_cast<float>(i) * ((cageW - 16.f) / 5.f);
			float offsetX = 0.f;
			float offsetY = 0.f;
			float alpha = 255.f;
			if (rescuePhase == 1)
			{
				const float rattle = std::clamp(rescueTimer / 1.05f, 0.f, 1.f);
				offsetX = std::sin(t * 54.f + static_cast<float>(i) * 1.7f) * 2.4f * rattle;
			}
			if (freed)
			{
				const float dir = (i % 2 == 0) ? -1.f : 1.f;
				offsetX += dir * breakT * (52.f + static_cast<float>(i) * 9.f);
				offsetY = -breakT * (38.f + static_cast<float>(i % 3) * 24.f);
				alpha = 255.f * (1.f - breakT);
			}
			const auto barAlpha = static_cast<std::uint8_t>(alpha);
			const float barTop = top + 14.f + offsetY;
			const float barHeight = cageH - 20.f;
			drawRect(window, {bx + offsetX, barTop}, {4.f, barHeight}, {30, 25, 40, barAlpha});
			drawRect(window, {bx + offsetX, barTop}, {1.4f, barHeight}, {104, 90, 128, barAlpha});
		}

		// Frame plates and rivets fade out with the bars.
		drawRect(window, {left - 6.f, top}, {cageW + 12.f, 14.f}, {36, 30, 46, frameAlpha});
		drawRect(window, {left - 6.f, top}, {cageW + 12.f, 3.f}, {116, 100, 142, frameAlpha});
		drawRect(window, {left - 6.f, bottom - 12.f}, {cageW + 12.f, 12.f}, {36, 30, 46, frameAlpha});
		drawRect(window, {left - 6.f, bottom - 12.f}, {cageW + 12.f, 3.f}, {96, 82, 120, frameAlpha});
		for (int i = 0; i < 4; ++i)
		{
			const float rivetX = left + 4.f + static_cast<float>(i) * ((cageW - 8.f) / 3.f);
			drawRect(window, {rivetX, top + 5.f}, {3.f, 3.f}, {150, 132, 176, frameAlpha});
		}

		if (rescuePhase == 0)
		{
			const bool allDefeated = std::none_of(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.alive; });
			if (allDefeated && std::abs(playerPosition.x - cx) < 470.f)
			{
				const float pulse = 0.75f + 0.25f * std::sin(t * 4.2f);
				drawCenteredText(window, font, "THE SHOGUN'S PRISONER", 13, {cx, top - 30.f},
					{255, static_cast<std::uint8_t>(168.f + 58.f * pulse), 212});
				drawCenteredText(window, font, "APPROACH TO BREAK THE CHAINS", 11, {cx, top - 12.f}, {236, 208, 232});
			}
		}
	}

	void Game::drawEnding() const
	{
		const float t = animClock.getElapsedTime().asSeconds();
		const float fade = std::clamp(endingTimer / 1.35f, 0.f, 1.f);
		const float ease = fade * fade * (3.f - 2.f * fade);
		window.clear({3, 1, 8});

		if (assets.hasEndingArt())
		{
			const sf::Texture& art = assets.endingArtTexture();
			const sf::Vector2u size = art.getSize();
			const float drift = 1.006f + 0.014f * (1.f - std::clamp(endingTimer / 26.f, 0.f, 1.f));
			const float cover = std::max(static_cast<float>(ScreenWidth) / static_cast<float>(size.x),
				static_cast<float>(ScreenHeight) / static_cast<float>(size.y)) * drift;
			sf::Sprite sprite(art);
			sprite.setOrigin({static_cast<float>(size.x) * 0.5f, static_cast<float>(size.y) * 0.5f});
			sprite.setPosition({static_cast<float>(ScreenWidth) * 0.5f, static_cast<float>(ScreenHeight) * 0.5f});
			sprite.setScale({cover, cover});
			sprite.setColor({255, 255, 255, static_cast<std::uint8_t>(255.f * ease)});
			window.draw(sprite);
		}

		// A few foreground petals keep the artwork breathing.
		for (int i = 0; i < 16; ++i)
		{
			const float seed = static_cast<float>(i) * 137.5f;
			const float speed = 16.f + static_cast<float>(i % 5) * 7.f;
			const float x = std::fmod(seed * 3.1f + t * (10.f + static_cast<float>(i % 4) * 6.f) +
				std::sin(t * 0.6f + seed) * 26.f, 1400.f) - 60.f;
			const float y = std::fmod(seed * 1.7f + t * speed, 860.f) - 70.f;
			const float radius = 2.2f + static_cast<float>(i % 3) * 1.1f;
			sf::CircleShape petal(radius);
			petal.setScale({1.f, 0.55f});
			petal.setOrigin({radius, radius});
			petal.setPosition({x, y});
			petal.setRotation(sf::degrees(t * 34.f + seed));
			petal.setFillColor({255, 170, 214, static_cast<std::uint8_t>(72.f * ease)});
			window.draw(petal);
		}

		const auto veil = static_cast<std::uint8_t>(205.f * (1.f - ease));
		if (veil > 0)
		{
			drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)},
				{0, 0, 0, veil});
		}
	}

	void Game::drawGameOver() const
	{
		const Skin& skin = Skins[static_cast<std::size_t>(skinIndex)];
		const bool nightmare = (gameMode == GameMode::Nightmare);
		const bool endless = (gameMode == GameMode::Endless);

		drawRect(window, {0.f, 0.f}, {static_cast<float>(ScreenWidth), static_cast<float>(ScreenHeight)}, {12, 8, 12, 218});
		drawNinjaPanel(window, {260.f, 205.f}, {760.f, 330.f}, {28, 14, 18, 240}, {16, 10, 14, 242},
			{235, 76, 86}, {255, 204, 120}, true);

		if (endless)
		{
			drawCenteredText(window, font, "ENDLESS RUN ENDED", 38, {640.f, 266.f}, {246, 242, 240});
			drawCenteredText(window, font,
				"WAVE REACHED: " + std::to_string(currentWave) +
				"     |     HIGHEST WAVE: " + std::to_string(highestWave) +
				(newWaveRecord ? "  [NEW RECORD!]" : ""),
				17, {640.f, 332.f}, newWaveRecord ? sf::Color(150, 255, 185) : sf::Color(255, 220, 130));
			drawCenteredText(window, font,
				"RUN KILLS: " + std::to_string(runKills) + "     |     LIFETIME KILLS: " + std::to_string(totalKills),
				15, {640.f, 378.f}, {210, 224, 224});

			const bool retryHover = isHovering(makeRect(345.f, 455.f, 280.f, 54.f));
			const bool lobbyHover = isHovering(makeRect(655.f, 455.f, 280.f, 54.f));
			drawNinjaPanel(window, {345.f, 455.f}, {280.f, 54.f},
				retryHover ? sf::Color(86, 30, 38, 245) : sf::Color(42, 20, 26, 238), {14, 10, 14, 240},
				retryHover ? sf::Color(255, 210, 120) : sf::Color(235, 76, 86), skin.accent, retryHover);
			drawNinjaPanel(window, {655.f, 455.f}, {280.f, 54.f},
				lobbyHover ? sf::Color(40, 70, 74, 245) : sf::Color(20, 30, 40, 238), {12, 16, 22, 240},
				lobbyHover ? skin.trail : sf::Color(72, 96, 106), skin.accent, lobbyHover);
			drawCenteredText(window, font, "RETRY ENDLESS", 16, {485.f, 482.f}, {255, 224, 152});
			drawCenteredText(window, font, "BACK TO LOBBY", 16, {795.f, 482.f}, skin.accent);
			return;
		}

		drawCenteredText(window, font, nightmare ? "NIGHTMARE RUN RESET" : "SHINOBI FALLEN", 38, {640.f, 282.f}, {246, 242, 240});
		drawCenteredText(window, font,
			nightmare ? "DUNGEON PROGRESS RESET  -  ENTER / CLICK TO RETRY TIER 1"
			: ("RUN KILLS: " + std::to_string(runKills) + "   -   ENTER / CLICK TO RETRY THIS TIER"),
			15, {640.f, 354.f}, skin.accent);

		const bool lobbyHover = isHovering(makeRect(655.f, 455.f, 280.f, 54.f));
		drawNinjaPanel(window, {655.f, 455.f}, {280.f, 54.f},
			lobbyHover ? sf::Color(40, 70, 74, 245) : sf::Color(20, 30, 40, 238), {12, 16, 22, 240},
			lobbyHover ? skin.trail : sf::Color(72, 96, 106), skin.accent, lobbyHover);
		drawCenteredText(window, font, "BACK TO LOBBY", 15, {795.f, 482.f}, skin.accent);
	}
}
