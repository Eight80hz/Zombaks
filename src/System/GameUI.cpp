#include "System/GameUI.hpp"
#include "System/GameRender.hpp"
#include "Hunter.hpp"
#include "Bot.hpp"

#include <cmath>
#include <cstdio>
#include <algorithm>

GameUI::GameUI() :
    _fontLoaded(false),
    _hasCyrillic(false),
    _width(1600.0f),
    _height(900.0f),
    _pulseTime(0.0f),
    _waveBannerTimer(0.0f),
    _waveBannerNum(1),
    _waveBannerNight(false),
    _waveBannerPhaseChanged(false),
    _selectedIndex(0)
{
}

sf::String GameUI::fromUtf8(const std::string& utf8)
{
    return sf::String::fromUtf8(utf8.begin(), utf8.end());
}

sf::String GameUI::tr(const std::string& ru, const std::string& en) const
{
    return _hasCyrillic ? fromUtf8(ru) : sf::String(en);
}

void GameUI::init(float width, float height)
{
    _width = width;
    _height = height;

    const char* boldFonts[] = {
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    for (const char* path : boldFonts)
    {
        if (_font.loadFromFile(path))
        {
            _fontLoaded = true;
            _hasCyrillic = true;
            break;
        }
    }

    if (!_fontRegular.loadFromFile("C:/Windows/Fonts/segoeui.ttf") &&
        !_fontRegular.loadFromFile("C:/Windows/Fonts/arial.ttf"))
    {
        _fontRegular = _font;
    }

    if (!_fontLoaded)
    {
        if (_font.loadFromFile("data/font.ttf"))
        {
            _fontRegular = _font;
            _fontLoaded = true;
            _hasCyrillic = false;
        }
    }
}

void GameUI::rebuildMenu(GameState state, const GameSettings& settings)
{
    _buttons.clear();
    _selectedIndex = 0;

    const float btnW = 400.0f;
    const float btnH = 50.0f;
    const float gap  = 10.0f;
    const float cx   = _width * 0.5f - btnW * 0.5f;

    auto addBtn = [&](float y, const std::string& ru, const std::string& en,
                      const std::string& valRu, const std::string& valEn, MenuAction action)
    {
        UIButton btn;
        btn.bounds = sf::FloatRect(cx, y, btnW, btnH);
        btn.label  = _hasCyrillic ? ru : en;
        btn.value  = _hasCyrillic ? valRu : valEn;
        btn.action = action;
        _buttons.push_back(btn);
    };

    if (state == GameState::MENU)
    {
        float startY = _height * 0.42f;
        addBtn(startY + (btnH + gap) * 0, u8"ИГРАТЬ", "PLAY", "", "", MenuAction::START_GAME);

        std::string botsRu = (settings.botCount == 0) ? u8"ВЫКЛ"
                           : (settings.botCount == 2) ? u8"2 (AK + ДРОБ.)"
                                                      : u8"3 (ОТРЯД)";
        std::string botsEn = (settings.botCount == 0) ? "OFF"
                           : (settings.botCount == 2) ? "2 (AK + SG)"
                                                      : "3 (SQUAD)";
        addBtn(startY + (btnH + gap) * 1, u8"БОТЫ", "BOTS", botsRu, botsEn, MenuAction::CYCLE_BOTS);

        std::string dnRu = (settings.dayNightMode == DayNightMode::AUTO_2_WAVES) ? u8"АВТО (2 ВОЛНЫ)"
                         : (settings.dayNightMode == DayNightMode::ALWAYS_DAY)   ? u8"ВСЕГДА ДЕНЬ"
                                                                                 : u8"ВСЕГДА НОЧЬ";
        std::string dnEn = (settings.dayNightMode == DayNightMode::AUTO_2_WAVES) ? "AUTO (2 WAVES)"
                         : (settings.dayNightMode == DayNightMode::ALWAYS_DAY)   ? "DAY ONLY"
                                                                                 : "NIGHT ONLY";
        addBtn(startY + (btnH + gap) * 2, u8"ЦИКЛ", "CYCLE", dnRu, dnEn, MenuAction::CYCLE_DAYNIGHT);

        addBtn(startY + (btnH + gap) * 3, u8"ВЫХОД", "EXIT", "", "", MenuAction::EXIT_GAME);
    }
    else if (state == GameState::PAUSED)
    {
        float startY = _height * 0.40f;
        addBtn(startY + (btnH + gap) * 0, u8"ПРОДОЛЖИТЬ", "RESUME", "", "", MenuAction::RESUME_GAME);
        addBtn(startY + (btnH + gap) * 1, u8"ЗАНОВО", "RESTART", "", "", MenuAction::RESTART_GAME);
        addBtn(startY + (btnH + gap) * 2, u8"ГЛАВНОЕ МЕНЮ", "MAIN MENU", "", "", MenuAction::GO_MAIN_MENU);
        addBtn(startY + (btnH + gap) * 3, u8"ВЫХОД", "EXIT", "", "", MenuAction::EXIT_GAME);
    }
    else if (state == GameState::GAME_OVER)
    {
        float startY = _height * 0.50f;
        addBtn(startY + (btnH + gap) * 0, u8"ИГРАТЬ СНОВА", "PLAY AGAIN", "", "", MenuAction::RESTART_GAME);
        addBtn(startY + (btnH + gap) * 1, u8"ГЛАВНОЕ МЕНЮ", "MAIN MENU", "", "", MenuAction::GO_MAIN_MENU);
        addBtn(startY + (btnH + gap) * 2, u8"ВЫХОД", "EXIT", "", "", MenuAction::EXIT_GAME);
    }
}

MenuAction GameUI::handleEvent(const sf::Event& event, const sf::RenderWindow& window, GameState state)
{
    if (state == GameState::PLAYING || _buttons.empty())
        return MenuAction::NONE;

    if (event.type == sf::Event::MouseMoved)
    {
        sf::Vector2f mouse = window.mapPixelToCoords(sf::Vector2i(event.mouseMove.x, event.mouseMove.y));
        for (size_t i = 0; i < _buttons.size(); ++i)
        {
            if (_buttons[i].bounds.contains(mouse))
            {
                _selectedIndex = static_cast<int>(i);
                break;
            }
        }
    }
    else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left)
    {
        sf::Vector2f mouse = window.mapPixelToCoords(sf::Vector2i(event.mouseButton.x, event.mouseButton.y));
        for (size_t i = 0; i < _buttons.size(); ++i)
        {
            if (_buttons[i].bounds.contains(mouse))
            {
                _selectedIndex = static_cast<int>(i);
                return _buttons[i].action;
            }
        }
    }
    else if (event.type == sf::Event::KeyPressed)
    {
        int count = static_cast<int>(_buttons.size());
        if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W)
        {
            _selectedIndex = (_selectedIndex - 1 + count) % count;
        }
        else if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S)
        {
            _selectedIndex = (_selectedIndex + 1) % count;
        }
        else if (event.key.code == sf::Keyboard::Return || event.key.code == sf::Keyboard::Space)
        {
            return _buttons[_selectedIndex].action;
        }
    }

    return MenuAction::NONE;
}

void GameUI::update(float dt, const sf::RenderWindow& window, GameState state)
{
    _pulseTime += dt;
    if (_waveBannerTimer > 0.0f)
        _waveBannerTimer = std::max(0.0f, _waveBannerTimer - dt);

    if (state != GameState::PLAYING && !_buttons.empty() && window.hasFocus())
    {
        sf::Vector2f mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        for (size_t i = 0; i < _buttons.size(); ++i)
        {
            if (_buttons[i].bounds.contains(mouse))
            {
                _selectedIndex = static_cast<int>(i);
                break;
            }
        }
    }
}

void GameUI::showWaveBanner(int wave, bool isNight, bool phaseChanged)
{
    _waveBannerNum = wave;
    _waveBannerNight = isNight;
    _waveBannerPhaseChanged = phaseChanged;
    _waveBannerTimer = phaseChanged ? 2.8f : 2.1f;
}

void GameUI::drawTextShadowed(sf::RenderWindow& window, const sf::String& str, unsigned int size,
                              float x, float y, sf::Color color, bool bold, bool centered)
{
    if (!_fontLoaded) return;

    const sf::Font& f = bold ? _font : _fontRegular;
    sf::Text shadow(str, f, size);
    sf::Text text(str, f, size);
    if (bold)
    {
        shadow.setStyle(sf::Text::Bold);
        text.setStyle(sf::Text::Bold);
    }

    if (centered)
    {
        sf::FloatRect b = text.getLocalBounds();
        float ox = b.left + b.width * 0.5f;
        float oy = b.top + b.height * 0.5f;
        shadow.setOrigin(ox, oy);
        text.setOrigin(ox, oy);
    }

    shadow.setFillColor(sf::Color(0, 0, 0, static_cast<sf::Uint8>(color.a * 0.72f)));
    shadow.setPosition(x + 1.5f, y + 1.5f);
    window.draw(shadow);

    text.setFillColor(color);
    text.setPosition(x, y);
    window.draw(text);
}

void GameUI::drawDayNightIcon(sf::RenderWindow& window, float x, float y, bool isNight, sf::Uint8 alpha)
{
    if (isNight)
    {
        // Minimal pale crescent moon
        sf::CircleShape moon(7.0f);
        moon.setOrigin(7.0f, 7.0f);
        moon.setPosition(x, y);
        moon.setFillColor(sf::Color(175, 205, 255, alpha));
        window.draw(moon);

        sf::CircleShape cutout(6.0f);
        cutout.setOrigin(6.0f, 6.0f);
        cutout.setPosition(x + 3.5f, y - 2.0f);
        cutout.setFillColor(sf::Color(14, 17, 23, alpha));
        window.draw(cutout);
    }
    else
    {
        // Minimal warm sun
        sf::CircleShape sun(6.0f);
        sun.setOrigin(6.0f, 6.0f);
        sun.setPosition(x, y);
        sun.setFillColor(sf::Color(250, 210, 105, alpha));
        window.draw(sun);
    }
}

void GameUI::drawButtons(sf::RenderWindow& window)
{
    for (size_t i = 0; i < _buttons.size(); ++i)
    {
        const UIButton& btn = _buttons[i];
        bool selected = (static_cast<int>(i) == _selectedIndex);

        sf::RectangleShape bg(sf::Vector2f(btn.bounds.width, btn.bounds.height));
        bg.setPosition(btn.bounds.left, btn.bounds.top);
        bg.setFillColor(selected ? sf::Color(255, 255, 255, 20) : sf::Color(255, 255, 255, 7));
        window.draw(bg);

        // Sleek left accent bar on selected item
        sf::RectangleShape bar(sf::Vector2f(selected ? 4.0f : 2.0f, btn.bounds.height));
        bar.setPosition(btn.bounds.left, btn.bounds.top);
        bar.setFillColor(selected ? sf::Color(225, 62, 58, 255) : sf::Color(255, 255, 255, 35));
        window.draw(bar);

        if (_fontLoaded)
        {
            if (btn.value.empty())
            {
                drawTextShadowed(window, fromUtf8(btn.label), 20,
                                 btn.bounds.left + btn.bounds.width * 0.5f,
                                 btn.bounds.top + btn.bounds.height * 0.5f,
                                 selected ? sf::Color::White : sf::Color(185, 192, 204),
                                 selected, true);
            }
            else
            {
                sf::Text lbl(fromUtf8(btn.label), selected ? _font : _fontRegular, 19);
                if (selected) lbl.setStyle(sf::Text::Bold);
                lbl.setFillColor(selected ? sf::Color::White : sf::Color(175, 182, 195));
                sf::FloatRect lb = lbl.getLocalBounds();
                lbl.setOrigin(0.0f, lb.top + lb.height * 0.5f);
                lbl.setPosition(btn.bounds.left + 22.0f, btn.bounds.top + btn.bounds.height * 0.5f);
                window.draw(lbl);

                sf::Text val(fromUtf8(btn.value), _font, 17);
                val.setStyle(sf::Text::Bold);
                val.setFillColor(selected ? sf::Color(245, 195, 95) : sf::Color(150, 162, 180));
                sf::FloatRect vb = val.getLocalBounds();
                val.setOrigin(vb.left + vb.width, vb.top + vb.height * 0.5f);
                val.setPosition(btn.bounds.left + btn.bounds.width - 20.0f, btn.bounds.top + btn.bounds.height * 0.5f);
                window.draw(val);
            }
        }
    }
}

void GameUI::drawMenu(sf::RenderWindow& window, const GameSettings& settings)
{
    sf::RectangleShape bg(sf::Vector2f(_width, _height));
    bg.setFillColor(sf::Color(11, 13, 18, 224));
    window.draw(bg);

    drawTextShadowed(window, "ZOMBIE V", 78, _width * 0.5f, _height * 0.22f, sf::Color(238, 60, 56), true, true);

    float lineAlpha = 130.0f + 50.0f * std::sin(_pulseTime * 2.2f);
    sf::RectangleShape line(sf::Vector2f(120.0f, 2.0f));
    line.setOrigin(60.0f, 1.0f);
    line.setPosition(_width * 0.5f, _height * 0.295f);
    line.setFillColor(sf::Color(225, 62, 58, static_cast<sf::Uint8>(lineAlpha)));
    window.draw(line);

    drawTextShadowed(window,
                     tr(u8"ВЫЖИВАНИЕ", "SURVIVAL SHOOTER"),
                     16, _width * 0.5f, _height * 0.33f, sf::Color(145, 154, 170), false, true);

    drawButtons(window);

    drawTextShadowed(window,
        tr(u8"WASD — движение   ·   Shift — бег   ·   ЛКМ — огонь   ·   R — перезарядка   ·   1-3 / Q / Колесо — оружие   ·   Esc — пауза",
           "WASD - Move   ·   Shift - Sprint   ·   LMB - Fire   ·   R - Reload   ·   1-3 / Q / Wheel - Weapons   ·   Esc - Pause"),
        15, _width * 0.5f, _height - 38.0f, sf::Color(135, 144, 160, 210), false, true);
}

void GameUI::drawPause(sf::RenderWindow& window)
{
    sf::RectangleShape overlay(sf::Vector2f(_width, _height));
    overlay.setFillColor(sf::Color(9, 11, 16, 178));
    window.draw(overlay);

    drawTextShadowed(window, tr(u8"ПАУЗА", "PAUSED"), 52, _width * 0.5f, _height * 0.28f, sf::Color::White, true, true);
    drawButtons(window);
}

void GameUI::drawGameOver(sf::RenderWindow& window, int wave, int kills, float survivedSec)
{
    sf::RectangleShape overlay(sf::Vector2f(_width, _height));
    overlay.setFillColor(sf::Color(24, 8, 10, 198));
    window.draw(overlay);

    drawTextShadowed(window, tr(u8"ВЫ ПОГИБЛИ", "YOU DIED"), 64, _width * 0.5f, _height * 0.25f, sf::Color(235, 60, 56), true, true);

    int mins = static_cast<int>(survivedSec) / 60;
    int secs = static_cast<int>(survivedSec) % 60;
    char timeBuf[32];
    std::snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", mins, secs);

    std::string statsRu = std::string(u8"ВОЛНА ") + std::to_string(wave) +
                          u8"   ·   УБИТО " + std::to_string(kills) +
                          u8"   ·   " + timeBuf;
    std::string statsEn = "WAVE " + std::to_string(wave) +
                          "   ·   KILLS " + std::to_string(kills) +
                          "   ·   " + timeBuf;

    drawTextShadowed(window, tr(statsRu, statsEn), 20, _width * 0.5f, _height * 0.37f, sf::Color(215, 218, 226), false, true);
    drawButtons(window);
}

void GameUI::drawBotIndicators(sf::RenderWindow& window)
{
    Bot* bot = nullptr;
    while (Bot::getNext(bot))
    {
        if (bot->isDone() || bot->isDying())
            continue;
        if (!GameRender::isVisible(bot))
            continue;

        sf::Vector2f screenPos = GameRender::worldToView(bot->getBodyCoord());
        float barW = 28.0f;
        float barX = screenPos.x - barW * 0.5f;
        float barY = screenPos.y - 34.0f;

        // Subtle weapon tag (AK / SG / PT)
        if (_fontLoaded && bot->getCurrentWeapon())
        {
            const std::string& wn = bot->getCurrentWeapon()->getName();
            const char* tag = (wn == "SHOTGUN") ? "SG" : (wn == "PISTOL") ? "PT" : "AK";
            drawTextShadowed(window, tag, 11, screenPos.x, barY - 10.0f, sf::Color(175, 215, 245, 190), true, true);
        }

        // Minimal HP bar (shown whenever injured or reloading)
        float hpRatio = std::max(0.0f, std::min(1.0f, bot->getLife() / bot->getMaxLife()));
        if (hpRatio < 0.99f)
        {
            sf::RectangleShape bg(sf::Vector2f(barW, 3.0f));
            bg.setPosition(barX, barY);
            bg.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(bg);

            sf::RectangleShape fill(sf::Vector2f(barW * hpRatio, 3.0f));
            fill.setPosition(barX, barY);
            fill.setFillColor(hpRatio > 0.4f ? sf::Color(95, 205, 130, 220) : sf::Color(235, 75, 65, 230));
            window.draw(fill);
        }

        // Minimal amber reload bar when bot is reloading
        if (bot->isReloading())
        {
            float relY = (hpRatio < 0.99f) ? (barY + 5.0f) : barY;
            sf::RectangleShape rbg(sf::Vector2f(barW, 3.0f));
            rbg.setPosition(barX, relY);
            rbg.setFillColor(sf::Color(0, 0, 0, 160));
            window.draw(rbg);

            sf::RectangleShape rfill(sf::Vector2f(barW * bot->getReloadProgress(), 3.0f));
            rfill.setPosition(barX, relY);
            rfill.setFillColor(sf::Color(250, 185, 65, 235));
            window.draw(rfill);
        }
    }
}

void GameUI::drawHUD(sf::RenderWindow& window, const Hunter* hunter, int wave, int zombiesLeft, int kills, bool isNight)
{
    if (!hunter)
        return;

    // Soft crimson damage flash vignette
    float dmgFlash = hunter->getDamageFlash();
    if (dmgFlash > 0.01f)
    {
        sf::RectangleShape flash(sf::Vector2f(_width, _height));
        flash.setFillColor(sf::Color(195, 18, 18, static_cast<sf::Uint8>(dmgFlash * 78.0f)));
        window.draw(flash);
    }

    // Minimal floating top strip (no heavy border)
    const float pillW = 360.0f;
    const float pillH = 34.0f;
    sf::RectangleShape topPill(sf::Vector2f(pillW, pillH));
    topPill.setOrigin(pillW * 0.5f, 0.0f);
    topPill.setPosition(_width * 0.5f, 16.0f);
    topPill.setFillColor(sf::Color(12, 15, 20, 135));
    window.draw(topPill);

    drawDayNightIcon(window, _width * 0.5f - pillW * 0.5f + 22.0f, 33.0f, isNight, 230);

    std::string topRu = std::string(u8"ВОЛНА ") + std::to_string(wave) +
                        u8"   ·   " + std::to_string(zombiesLeft) + u8" ЗОМБИ" +
                        u8"   ·   " + std::to_string(kills) + u8" УБИТО";
    std::string topEn = "WAVE " + std::to_string(wave) +
                        "   ·   " + std::to_string(zombiesLeft) + " LEFT" +
                        "   ·   " + std::to_string(kills) + " KILLS";
    drawTextShadowed(window, tr(topRu, topEn), 15, _width * 0.5f + 10.0f, 33.0f, sf::Color(232, 236, 244, 235), true, true);

    // Subtle wave / day-night transition banner
    if (_waveBannerTimer > 0.0f)
    {
        float dur = _waveBannerPhaseChanged ? 2.8f : 2.1f;
        float alphaFactor = std::min(1.0f, _waveBannerTimer / 0.55f);
        if (_waveBannerTimer > dur - 0.35f)
            alphaFactor = (dur - _waveBannerTimer) / 0.35f;
        sf::Uint8 a = static_cast<sf::Uint8>(std::max(0.0f, std::min(1.0f, alphaFactor)) * 245.0f);

        std::string wRu = std::string(u8"ВОЛНА ") + std::to_string(_waveBannerNum);
        std::string wEn = "WAVE " + std::to_string(_waveBannerNum);
        drawTextShadowed(window, tr(wRu, wEn), 44, _width * 0.5f, _height * 0.21f, sf::Color(245, 245, 248, a), true, true);

        if (_waveBannerPhaseChanged)
        {
            sf::Color subCol = _waveBannerNight ? sf::Color(150, 188, 255, a) : sf::Color(250, 210, 115, a);
            drawTextShadowed(window,
                             _waveBannerNight ? tr(u8"НАСТУПАЕТ НОЧЬ", "NIGHTFALL")
                                              : tr(u8"РАССВЕТ", "DAYBREAK"),
                             17, _width * 0.5f, _height * 0.26f, subCol, false, true);
        }
    }

    // Bottom-left: Ultra-clean minimal HP & Stamina bars (no outer box)
    const float lx = 32.0f;
    const float ly = _height - 46.0f;
    const float barW = 210.0f;

    float hpRatio = std::max(0.0f, std::min(1.0f, hunter->getLife() / hunter->getMaxLife()));
    sf::RectangleShape hpBg(sf::Vector2f(barW, 8.0f));
    hpBg.setPosition(lx, ly);
    hpBg.setFillColor(sf::Color(12, 15, 20, 165));
    window.draw(hpBg);

    sf::Color hpColor = (hpRatio > 0.5f) ? sf::Color(92, 208, 122, 235)
                      : (hpRatio > 0.25f) ? sf::Color(242, 182, 58, 235)
                                          : sf::Color(232, 56, 54, 245);
    sf::RectangleShape hpFill(sf::Vector2f(barW * hpRatio, 8.0f));
    hpFill.setPosition(lx, ly);
    hpFill.setFillColor(hpColor);
    window.draw(hpFill);

    drawTextShadowed(window, std::to_string(hunter->getLife()), 16, lx + barW + 12.0f, ly - 6.0f, sf::Color(235, 238, 244, 225), true, false);

    // Whisper-thin stamina line (brightens when actively used)
    float stamRatio = std::max(0.0f, std::min(1.0f, hunter->getStamina() / 100.0f));
    sf::Uint8 stamAlpha = (stamRatio < 0.99f) ? 215 : 85;
    sf::RectangleShape stBg(sf::Vector2f(barW, 3.0f));
    stBg.setPosition(lx, ly + 13.0f);
    stBg.setFillColor(sf::Color(12, 15, 20, static_cast<sf::Uint8>(stamAlpha * 0.7f)));
    window.draw(stBg);

    sf::RectangleShape stFill(sf::Vector2f(barW * stamRatio, 3.0f));
    stFill.setPosition(lx, ly + 13.0f);
    stFill.setFillColor(sf::Color(105, 190, 245, stamAlpha));
    window.draw(stFill);

    // Bottom-right: Minimalist weapon & ammo display (no heavy box)
    Weapon* weapon = hunter->getCurrentWeapon();
    if (weapon && _fontLoaded)
    {
        const float rx = _width - 34.0f;
        const float ry = _height - 32.0f;

        std::string wName = weapon->getName();
        if (_hasCyrillic)
        {
            if (wName == "SHOTGUN") wName = u8"ДРОБОВИК";
            else if (wName == "PISTOL") wName = u8"ПИСТОЛЕТ";
        }

        // Big current ammo + small mag size
        std::string curStr = std::to_string(weapon->getCurrentAmmo());
        std::string maxStr = " / " + std::to_string(weapon->getMagazineSize());

        sf::Text maxTxt(maxStr, _fontRegular, 18);
        maxTxt.setFillColor(sf::Color(165, 174, 188, 210));
        sf::FloatRect mb = maxTxt.getLocalBounds();
        maxTxt.setOrigin(mb.left + mb.width, mb.top + mb.height);
        maxTxt.setPosition(rx, ry - 20.0f);

        sf::Text curTxt(curStr, _font, 36);
        curTxt.setStyle(sf::Text::Bold);
        bool lowAmmo = weapon->getCurrentAmmo() <= std::max<size_t>(1, weapon->getMagazineSize() / 4);
        curTxt.setFillColor(lowAmmo ? sf::Color(242, 76, 68, 245) : sf::Color(245, 247, 250, 245));
        sf::FloatRect cb = curTxt.getLocalBounds();
        curTxt.setOrigin(cb.left + cb.width, cb.top + cb.height);
        curTxt.setPosition(rx - mb.width - 4.0f, ry - 18.0f);

        // Soft shadows
        sf::Text curShadow = curTxt;
        curShadow.setFillColor(sf::Color(0, 0, 0, 165));
        curShadow.move(1.5f, 1.5f);
        window.draw(curShadow);
        window.draw(curTxt);
        window.draw(maxTxt);

        // Weapon name subtly above or left, plus thin reload bar when reloading
        if (hunter->isReloading())
        {
            const float relW = 140.0f;
            sf::RectangleShape rbg(sf::Vector2f(relW, 4.0f));
            rbg.setPosition(rx - relW, ry - 6.0f);
            rbg.setFillColor(sf::Color(15, 18, 24, 180));
            window.draw(rbg);

            sf::RectangleShape rfill(sf::Vector2f(relW * hunter->getReloadProgress(), 4.0f));
            rfill.setPosition(rx - relW, ry - 6.0f);
            rfill.setFillColor(sf::Color(248, 185, 65, 240));
            window.draw(rfill);
        }
        else
        {
            // Minimal weapon name & 3 tiny slot markers
            sf::Text nameTxt(fromUtf8(wName), _fontRegular, 14);
            nameTxt.setFillColor(sf::Color(210, 216, 226, 200));
            sf::FloatRect nb = nameTxt.getLocalBounds();
            nameTxt.setOrigin(nb.left + nb.width, nb.top + nb.height);
            nameTxt.setPosition(rx - 72.0f, ry - 1.0f);
            window.draw(nameTxt);

            int activeRank = hunter->getWeaponRank();
            for (int i = 0; i < 3; ++i)
            {
                sf::RectangleShape pip(sf::Vector2f(16.0f, 3.0f));
                pip.setPosition(rx - 58.0f + i * 21.0f, ry - 6.0f);
                pip.setFillColor(i == activeRank
                                     ? sf::Color(248, 195, 82, 240)
                                     : sf::Color(255, 255, 255, 60));
                window.draw(pip);
            }
        }
    }
}

void GameUI::drawCrosshair(sf::RenderWindow& window, const Hunter* hunter)
{
    if (!window.hasFocus())
        return;

    sf::Vector2f pos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

    float gap = 7.0f;
    if (hunter && hunter->getCurrentWeapon())
    {
        float spread = hunter->getCurrentWeapon()->getSpreadAngle();
        gap = 6.0f + spread * 145.0f;
    }

    const float lineLen = 8.5f;
    const float thickness = 1.6f;
    sf::Color color = (hunter && hunter->isReloading())
                          ? sf::Color(250, 185, 68, 225)
                          : sf::Color(245, 247, 250, 225);

    auto drawBar = [&](float x, float y, float w, float h)
    {
        sf::RectangleShape outline(sf::Vector2f(w + 2.0f, h + 2.0f));
        outline.setPosition(x - 1.0f, y - 1.0f);
        outline.setFillColor(sf::Color(0, 0, 0, 140));
        window.draw(outline);

        sf::RectangleShape bar(sf::Vector2f(w, h));
        bar.setPosition(x, y);
        bar.setFillColor(color);
        window.draw(bar);
    };

    drawBar(pos.x - gap - lineLen, pos.y - thickness * 0.5f, lineLen, thickness);
    drawBar(pos.x + gap,           pos.y - thickness * 0.5f, lineLen, thickness);
    drawBar(pos.x - thickness * 0.5f, pos.y - gap - lineLen, thickness, lineLen);
    drawBar(pos.x - thickness * 0.5f, pos.y + gap,           thickness, lineLen);

    sf::CircleShape dot(1.6f);
    dot.setOrigin(1.6f, 1.6f);
    dot.setPosition(pos);
    dot.setFillColor(sf::Color(255, 78, 72, 230));
    window.draw(dot);

    if (hunter && hunter->isReloading())
    {
        const float bw = 36.0f;
        const float bh = 3.0f;
        sf::RectangleShape bg(sf::Vector2f(bw, bh));
        bg.setPosition(pos.x - bw * 0.5f, pos.y + gap + lineLen + 8.0f);
        bg.setFillColor(sf::Color(0, 0, 0, 165));
        window.draw(bg);

        sf::RectangleShape fill(sf::Vector2f(bw * hunter->getReloadProgress(), bh));
        fill.setPosition(pos.x - bw * 0.5f, pos.y + gap + lineLen + 8.0f);
        fill.setFillColor(sf::Color(250, 185, 68, 240));
        window.draw(fill);
    }
}
