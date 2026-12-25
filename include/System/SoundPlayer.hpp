#ifndef SOUNDPLAYER_HPP_INCLUDED
#define SOUNDPLAYER_HPP_INCLUDED

#include <SFML/Audio.hpp>
#include <string>
#include <list>
#include <vector>

struct SoundHandler
{
    size_t maxLivingSounds;
    sf::SoundBuffer soundBuffer;
    std::list<sf::Sound> livingSounds;

    void update();
};

enum class SynthSFX
{
    RELOAD_START,
    RELOAD_FINISH,
    SHELL_LOAD,
    DRY_FIRE,
    FLESH_HIT
};

class SoundPlayer
{
public:
    static void      initSynthesizedSFX();
    static void      playSFX(SynthSFX sfx, float volume = 55.0f, float pitch = 1.0f);
    static void      playInstanceOf(size_t soundID, float volume = 100.0f, float pitch = 1.0f);
    static size_t    registerSound(const std::string& filename, size_t maxSounds = 12);
    static size_t    registerFromSamples(const std::vector<sf::Int16>& samples, unsigned int sampleRate, size_t maxSounds = 10);
    static sf::Sound getInstanceOf(size_t soundID);
    static void      stopAll();

private:
    static std::vector<SoundHandler> _buffers;
    static size_t _sfxReloadStart;
    static size_t _sfxReloadFinish;
    static size_t _sfxShellLoad;
    static size_t _sfxDryFire;
    static size_t _sfxFleshHit;
    static bool   _sfxInitialized;
};

#endif // SOUNDPLAYER_HPP_INCLUDED
