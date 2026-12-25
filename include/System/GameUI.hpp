#ifndef GAMEUI_HPP_INCLUDED
#define GAMEUI_HPP_INCLUDED

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class Hunter;

enum class GameState
{
    MENU,
    PLAYING,
    PAUSED,
    GAME_OVER
};

enum class DayNightMode
{
    AUTO_2_WAVES,
    ALWAYS_DAY,
    ALWAYS_NIGHT
};

struct GameSettings
{
    int          botCount     = 0; // 0 = Solo, 2 = AK+Shotgun, 3 = AK+Shotgun+Pistol
    DayNightMode dayNightMode = DayNightMode::AUTO_2_WAVES;
};

enum class MenuAction
{
    NONE,
    START_GAME,
    RESUME_GAME,
    RESTART_GAME,
    CYCLE_BOTS,
    CYCLE_DAYNIGHT,
    GO_MAIN_MENU,
    EXIT_GAME
};

struct UIButton
{
    sf::FloatRect bounds;
    std::string   label;
    std::string   value;
    MenuAction    action;
};

class GameUI
{
public:
    GameUI();

    void init(float width, float height);
    void rebuildMenu(GameState state, const GameSettings& settings);

    MenuAction handleEvent(const sf::Event& event, const sf::RenderWindow& window, GameState state);
    void update(float dt, const sf::RenderWindow& window, GameState state);

    void showWaveBanner(int wave, bool isNight, bool phaseChanged);

    void drawMenu(sf::RenderWindow& window, const GameSettings& settings);
    void drawPause(sf::RenderWindow& window);
    void drawGameOver(sf::RenderWindow& window, int wave, int kills, float survivedSec);
    void drawBotIndicators(sf::RenderWindow& window);
    void drawHUD(sf::RenderWindow& window, const Hunter* hunter, int wave, int zombiesLeft, int kills, bool isNight);
    void drawCrosshair(sf::RenderWindow& window, const Hunter* hunter);

private:
    sf::String tr(const std::string& ru, const std::string& en) const;
    static sf::String fromUtf8(const std::string& utf8);
    void drawButtons(sf::RenderWindow& window);
    void drawTextShadowed(sf::RenderWindow& window, const sf::String& str, unsigned int size,
                          float x, float y, sf::Color color, bool bold = false, bool centered = false);
    void drawDayNightIcon(sf::RenderWindow& window, float x, float y, bool isNight, sf::Uint8 alpha = 230);

    sf::Font _font;
    sf::Font _fontRegular;
    bool     _fontLoaded;
    bool     _hasCyrillic;

    float _width;
    float _height;
    float _pulseTime;
    float _waveBannerTimer;
    int   _waveBannerNum;
    bool  _waveBannerNight;
    bool  _waveBannerPhaseChanged;

    std::vector<UIButton> _buttons;
    int _selectedIndex;
};

#endif // GAMEUI_HPP_INCLUDED
