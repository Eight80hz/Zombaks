#include <iostream>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <vector>
#include <SFML/Graphics.hpp>

#ifdef _WIN32
#include <windows.h>
#endif

#include "System/GameWorld.hpp"
#include "System/GameRender.hpp"
#include "System/GameUI.hpp"
#include "System/Utils.hpp"

#include "Bot.hpp"
#include "Props/Props.hpp"
#include "Hunter.hpp"
#include "Zombie.hpp"

namespace
{
    constexpr unsigned int WIN_WIDTH  = 1600;
    constexpr unsigned int WIN_HEIGHT = 900;

    void setWorkingDirectoryToExeDir()
    {
#ifdef _WIN32
        char path[MAX_PATH];
        DWORD len = GetModuleFileNameA(nullptr, path, MAX_PATH);
        if (len > 0 && len < MAX_PATH)
        {
            for (int i = static_cast<int>(len) - 1; i >= 0; --i)
            {
                if (path[i] == '\\' || path[i] == '/')
                {
                    path[i] = '\0';
                    SetCurrentDirectoryA(path);
                    break;
                }
            }
        }
#endif
    }

    sf::View makeLetterboxView(unsigned int winW, unsigned int winH)
    {
        sf::View view(sf::FloatRect(0.0f, 0.0f, static_cast<float>(WIN_WIDTH), static_cast<float>(WIN_HEIGHT)));
        if (winW == 0 || winH == 0)
            return view;

        float windowRatio = static_cast<float>(winW) / static_cast<float>(winH);
        float viewRatio   = static_cast<float>(WIN_WIDTH) / static_cast<float>(WIN_HEIGHT);
        float sizeX = 1.0f;
        float sizeY = 1.0f;
        float posX  = 0.0f;
        float posY  = 0.0f;

        if (windowRatio > viewRatio)
        {
            sizeX = viewRatio / windowRatio;
            posX  = (1.0f - sizeX) * 0.5f;
        }
        else
        {
            sizeY = windowRatio / viewRatio;
            posY  = (1.0f - sizeY) * 0.5f;
        }

        view.setViewport(sf::FloatRect(posX, posY, sizeX, sizeY));
        return view;
    }

    bool computeWaveIsNight(int wave, DayNightMode mode)
    {
        if (mode == DayNightMode::ALWAYS_DAY)   return false;
        if (mode == DayNightMode::ALWAYS_NIGHT) return true;
        // Waves 1-2: Day, Waves 3-4: Night, Waves 5-6: Day, ...
        return (((wave - 1) / 2) % 2) == 1;
    }

    // Spawns zombies strictly along off-screen map edges in organic packs (never pops in mid-map!)
    struct WaveSpawner
    {
        int   wave = 1;
        int   remainingToSpawn = 0;
        float packTimer = 0.0f;

        void startWave(int w)
        {
            wave = w;
            remainingToSpawn = 10 + w * 5 + (w * w) / 2;
            packTimer = 0.0f; // First pack arrives immediately from the outer edges
        }

        Vec2 pickOffscreenEdgePoint(int preferredEdge) const
        {
            const float edgePad = 24.0f;
            const float spanMin = 90.0f;
            const float spanMax = static_cast<float>(MAP_SIZE) - 90.0f;

            for (int attempt = 0; attempt < 24; ++attempt)
            {
                int edge = (attempt < 6) ? preferredEdge : getRandInt(0, 3);
                Vec2 p(0.0f, 0.0f);
                switch (edge)
                {
                    case 0: p = Vec2(getRandFloat(spanMin, spanMax), edgePad); break;                      // North
                    case 1: p = Vec2(getRandFloat(spanMin, spanMax), static_cast<float>(MAP_SIZE) - edgePad); break; // South
                    case 2: p = Vec2(edgePad, getRandFloat(spanMin, spanMax)); break;                      // West
                    default: p = Vec2(static_cast<float>(MAP_SIZE) - edgePad, getRandFloat(spanMin, spanMax)); break; // East
                }

                // Never spawn within player's visible screen + safety margin
                if (!GameRender::isVisible(p, 160.0f))
                    return p;
            }

            // Fallback: corner furthest from player
            return Vec2(edgePad, edgePad);
        }

        void update(float dt, GameWorld& world)
        {
            if (remainingToSpawn <= 0)
                return;

            packTimer -= dt;
            if (packTimer > 0.0f)
                return;

            int packSize = std::min(remainingToSpawn, getRandInt(3, 5 + std::min(5, wave)));
            int edge = getRandInt(0, 3);
            Vec2 anchor = pickOffscreenEdgePoint(edge);

            for (int i = 0; i < packSize; ++i)
            {
                Vec2 pos = anchor;
                // Slight natural spread along the edge for the pack
                if (edge == 0 || edge == 1)
                {
                    pos.x = std::max(40.0f, std::min(static_cast<float>(MAP_SIZE) - 40.0f, anchor.x + getRandFloat(-110.0f, 110.0f)));
                    pos.y += (edge == 0 ? 1.0f : -1.0f) * getRandFloat(0.0f, 28.0f);
                }
                else
                {
                    pos.y = std::max(40.0f, std::min(static_cast<float>(MAP_SIZE) - 40.0f, anchor.y + getRandFloat(-110.0f, 110.0f)));
                    pos.x += (edge == 2 ? 1.0f : -1.0f) * getRandFloat(0.0f, 28.0f);
                }

                ZombieVariant variant = Zombie::pickVariantForWave(wave);
                Zombie* z = Zombie::newEntity(pos.x, pos.y, variant);
                world.addEntity(z);
            }

            remainingToSpawn -= packSize;
            packTimer = std::max(1.25f, 2.5f - wave * 0.12f);
        }
    };

    void startNewSession(GameWorld& world, const GameSettings& settings,
                         Hunter*& player, int& waveCount, float& survivedSec,
                         sf::Vector2f& cameraPos, GameUI& ui, WaveSpawner& spawner, bool& currentIsNight)
    {
        world.clear();

        const float center = static_cast<float>(MAP_SIZE) * 0.5f;
        cameraPos = sf::Vector2f(center, center);
        GameRender::setFocus(cameraPos);

        player = Hunter::newEntity(center, center);
        world.addEntity(player);

        // Spawn allied bots with distinct weapons (AK-47, Shotgun, Pistol)
        if (settings.botCount >= 2)
        {
            world.addEntity(Bot::newEntity(center - 75.0f, center + 40.0f, 0)); // AK-47
            world.addEntity(Bot::newEntity(center + 75.0f, center + 40.0f, 1)); // Shotgun
        }
        if (settings.botCount >= 3)
        {
            world.addEntity(Bot::newEntity(center, center + 85.0f, 2));         // Pistol
        }

        waveCount = 1;
        survivedSec = 0.0f;
        currentIsNight = computeWaveIsNight(waveCount, settings.dayNightMode);
        GameRender::setNightMode(currentIsNight, true);
        GameRender::updateDayNight(0.0f);

        spawner.startWave(waveCount);
        ui.showWaveBanner(waveCount, currentIsNight, false);
    }
}

int main(int argc, char** argv)
{
    setWorkingDirectoryToExeDir();
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    bool smokeTest = false;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--smoke-test") == 0)
            smokeTest = true;
    }

    sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    unsigned int initW = std::min(WIN_WIDTH, desktop.width > 120 ? desktop.width - 80 : WIN_WIDTH);
    unsigned int initH = std::min(WIN_HEIGHT, desktop.height > 120 ? desktop.height - 80 : WIN_HEIGHT);

    sf::ContextSettings contextSettings;
    contextSettings.antialiasingLevel = 0;

    sf::RenderWindow window(sf::VideoMode(initW, initH), "Zombie V", sf::Style::Default, contextSettings);
    window.setFramerateLimit(60);
    window.setView(makeLetterboxView(initW, initH));

    GameRender::initialize(WIN_WIDTH, WIN_HEIGHT);
    GameWorld world;
    world.initEventHandler(window);
    world.initializeWeapons();
    world.getPhyManager().setGravity(Vec2(0.0f, 0.0f));

    GameSettings settings;
    GameUI ui;
    ui.init(static_cast<float>(WIN_WIDTH), static_cast<float>(WIN_HEIGHT));

    GameState state = GameState::MENU;
    ui.rebuildMenu(state, settings);

    Hunter* player = nullptr;
    WaveSpawner spawner;
    int   waveCount = 0;
    float survivedSec = 0.0f;
    float waveDelayTimer = 0.0f;
    bool  currentIsNight = false;
    sf::Vector2f cameraPos(MAP_SIZE * 0.5f, MAP_SIZE * 0.5f);
    GameRender::setFocus(cameraPos);

    if (smokeTest)
    {
        settings.botCount = 3;
        settings.dayNightMode = DayNightMode::AUTO_2_WAVES;
        startNewSession(world, settings, player, waveCount, survivedSec, cameraPos, ui, spawner, currentIsNight);
        for (int f = 0; f < 10; ++f)
        {
            spawner.update(DT, world);
            GameRender::updateDayNight(DT);
            world.update();
            GameRender::clear();
            world.render();
            window.clear(sf::Color::Black);
            GameRender::display(&window);
            ui.drawBotIndicators(window);
            ui.drawHUD(window, player, waveCount,
                       static_cast<int>(Zombie::getObjectsCount()) + spawner.remainingToSpawn,
                       world.getKillCount(), currentIsNight);
            window.display();
        }
        // Also test night transition rendering cleanly
        GameRender::setNightMode(true, true);
        GameRender::updateDayNight(DT);
        GameRender::clear();
        world.render();
        GameRender::display(&window);
        window.display();

        world.clear();
        window.close();
        return 0;
    }

    sf::Clock frameClock;
    while (window.isOpen())
    {
        float frameDt = std::min(0.05f, frameClock.restart().asSeconds());

        sf::Event event;
        while (window.pollEvent(event))
        {
            if (event.type == sf::Event::Closed)
            {
                window.close();
                break;
            }
            if (event.type == sf::Event::Resized)
            {
                window.setView(makeLetterboxView(event.size.width, event.size.height));
            }
            if (event.type == sf::Event::MouseWheelScrolled && state == GameState::PLAYING)
            {
                world.getEventsMutable().addScrollDelta(event.mouseWheelScroll.delta);
            }
            if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
            {
                if (state == GameState::PLAYING)
                {
                    state = GameState::PAUSED;
                    window.setMouseCursorVisible(true);
                    ui.rebuildMenu(state, settings);
                    continue;
                }
                else if (state == GameState::PAUSED)
                {
                    state = GameState::PLAYING;
                    window.setMouseCursorVisible(false);
                    continue;
                }
            }

            if (state != GameState::PLAYING)
            {
                MenuAction action = ui.handleEvent(event, window, state);
                switch (action)
                {
                    case MenuAction::START_GAME:
                    case MenuAction::RESTART_GAME:
                        startNewSession(world, settings, player, waveCount, survivedSec, cameraPos, ui, spawner, currentIsNight);
                        state = GameState::PLAYING;
                        waveDelayTimer = 0.0f;
                        window.setMouseCursorVisible(false);
                        break;

                    case MenuAction::RESUME_GAME:
                        state = GameState::PLAYING;
                        window.setMouseCursorVisible(false);
                        break;

                    case MenuAction::CYCLE_BOTS:
                        if (settings.botCount == 0) settings.botCount = 2;
                        else if (settings.botCount == 2) settings.botCount = 3;
                        else settings.botCount = 0;
                        ui.rebuildMenu(state, settings);
                        break;

                    case MenuAction::CYCLE_DAYNIGHT:
                        if (settings.dayNightMode == DayNightMode::AUTO_2_WAVES)
                            settings.dayNightMode = DayNightMode::ALWAYS_DAY;
                        else if (settings.dayNightMode == DayNightMode::ALWAYS_DAY)
                            settings.dayNightMode = DayNightMode::ALWAYS_NIGHT;
                        else
                            settings.dayNightMode = DayNightMode::AUTO_2_WAVES;
                        ui.rebuildMenu(state, settings);
                        break;

                    case MenuAction::GO_MAIN_MENU:
                        world.clear();
                        player = nullptr;
                        state = GameState::MENU;
                        window.setMouseCursorVisible(true);
                        ui.rebuildMenu(state, settings);
                        break;

                    case MenuAction::EXIT_GAME:
                        window.close();
                        break;

                    default:
                        break;
                }
            }
        }

        if (!window.isOpen())
            break;

        ui.update(frameDt, window, state);

        if (state == GameState::PLAYING && player)
        {
            survivedSec += DT;
            GameRender::updateDayNight(DT);
            spawner.update(DT, world);

            if (Zombie::getObjectsCount() == 0 && spawner.remainingToSpawn == 0)
            {
                waveDelayTimer += DT;
                if (waveDelayTimer >= 1.6f)
                {
                    waveDelayTimer = 0.0f;
                    ++waveCount;

                    // Small recovery bonus between waves for player & surviving allies
                    player->addLife(20.0f);
                    Bot* b = nullptr;
                    while (Bot::getNext(b))
                    {
                        if (!b->isDone() && !b->isDying())
                            b->addLife(25.0f);
                    }

                    bool nextNight = computeWaveIsNight(waveCount, settings.dayNightMode);
                    bool phaseChanged = (nextNight != currentIsNight);
                    currentIsNight = nextNight;
                    GameRender::setNightMode(currentIsNight, false); // Smooth dusk/dawn transition

                    spawner.startWave(waveCount);
                    ui.showWaveBanner(waveCount, currentIsNight, phaseChanged);
                }
            }

            world.update();

            if (player->isDone() || player->isDying())
            {
                state = GameState::GAME_OVER;
                window.setMouseCursorVisible(true);
                ui.rebuildMenu(state, settings);
            }
            else
            {
                Vec2 p = player->getBodyCoord();
                Vec2 mouseW = world.getEvents().getMouseWorldPosition();
                float lookX = std::max(-85.0f, std::min(85.0f, (mouseW.x - p.x) * 0.14f));
                float lookY = std::max(-85.0f, std::min(85.0f, (mouseW.y - p.y) * 0.14f));

                float targetX = p.x + lookX;
                float targetY = p.y + lookY;
                cameraPos.x += (targetX - cameraPos.x) * 0.18f;
                cameraPos.y += (targetY - cameraPos.y) * 0.18f;
                GameRender::setFocus(cameraPos);
            }
        }

        window.clear(sf::Color(10, 12, 16));

        GameRender::clear();
        if (state != GameState::MENU)
        {
            world.render();
        }
        GameRender::display(&window);

        int totalZombiesLeft = static_cast<int>(Zombie::getObjectsCount()) + spawner.remainingToSpawn;

        if (state == GameState::MENU)
        {
            ui.drawMenu(window, settings);
        }
        else if (state == GameState::PLAYING)
        {
            ui.drawBotIndicators(window);
            ui.drawHUD(window, player, waveCount, totalZombiesLeft, world.getKillCount(), currentIsNight);
            ui.drawCrosshair(window, player);
        }
        else if (state == GameState::PAUSED)
        {
            ui.drawBotIndicators(window);
            ui.drawHUD(window, player, waveCount, totalZombiesLeft, world.getKillCount(), currentIsNight);
            ui.drawPause(window);
        }
        else if (state == GameState::GAME_OVER)
        {
            ui.drawGameOver(window, waveCount, world.getKillCount(), survivedSec);
        }

        window.display();
    }

    world.clear();
    return 0;
}
