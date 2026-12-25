#include "System/SoundPlayer.hpp"
#include <cmath>
#include <cstdlib>
#include <algorithm>

std::vector<SoundHandler> SoundPlayer::_buffers;
size_t SoundPlayer::_sfxReloadStart  = 0;
size_t SoundPlayer::_sfxReloadFinish = 0;
size_t SoundPlayer::_sfxShellLoad    = 0;
size_t SoundPlayer::_sfxDryFire      = 0;
size_t SoundPlayer::_sfxFleshHit     = 0;
bool   SoundPlayer::_sfxInitialized  = false;

namespace
{
    constexpr unsigned int SAMPLE_RATE = 44100;

    float randNoise()
    {
        return (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX)) * 2.0f - 1.0f;
    }

    std::vector<sf::Int16> makeMetallicClick(float durationSec, float freq1, float freq2, float decay, float gain)
    {
        size_t count = static_cast<size_t>(SAMPLE_RATE * durationSec);
        std::vector<sf::Int16> samples(count, 0);
        for (size_t i = 0; i < count; ++i)
        {
            float t = static_cast<float>(i) / SAMPLE_RATE;
            float env = std::exp(-t * decay);
            float tone = 0.55f * std::sin(2.0f * 3.1415926f * freq1 * t)
                       + 0.30f * std::sin(2.0f * 3.1415926f * freq2 * t)
                       + 0.45f * randNoise() * std::exp(-t * decay * 1.4f);
            float v = std::max(-1.0f, std::min(1.0f, tone * env * gain));
            samples[i] = static_cast<sf::Int16>(v * 30000.0f);
        }
        return samples;
    }

    std::vector<sf::Int16> makeDoubleClack(float gapSec, float f1, float f2)
    {
        auto first  = makeMetallicClick(0.065f, f1, f1 * 2.3f, 52.0f, 0.72f);
        auto second = makeMetallicClick(0.085f, f2, f2 * 1.9f, 38.0f, 0.90f);
        size_t offset = static_cast<size_t>(SAMPLE_RATE * gapSec);
        std::vector<sf::Int16> out(offset + second.size(), 0);
        for (size_t i = 0; i < first.size() && i < out.size(); ++i)
            out[i] = first[i];
        for (size_t i = 0; i < second.size(); ++i)
        {
            int mixed = static_cast<int>(out[offset + i]) + static_cast<int>(second[i]);
            out[offset + i] = static_cast<sf::Int16>(std::max(-32767, std::min(32767, mixed)));
        }
        return out;
    }

    std::vector<sf::Int16> makeFleshThud()
    {
        size_t count = static_cast<size_t>(SAMPLE_RATE * 0.085f);
        std::vector<sf::Int16> samples(count, 0);
        float lp = 0.0f;
        for (size_t i = 0; i < count; ++i)
        {
            float t = static_cast<float>(i) / SAMPLE_RATE;
            float env = std::exp(-t * 42.0f);
            float freq = 145.0f - 85.0f * (t / 0.085f);
            float body = std::sin(2.0f * 3.1415926f * freq * t);
            lp = lp * 0.84f + randNoise() * 0.16f;
            float v = std::max(-1.0f, std::min(1.0f, (body * 0.65f + lp * 0.65f) * env * 0.85f));
            samples[i] = static_cast<sf::Int16>(v * 28000.0f);
        }
        return samples;
    }
}

void SoundHandler::update()
{
    livingSounds.remove_if([](sf::Sound& s){ return s.getStatus() == sf::Sound::Stopped; });
}

size_t SoundPlayer::registerSound(const std::string& filename, size_t maxSounds)
{
    _buffers.push_back(SoundHandler());
    SoundHandler& handler = _buffers.back();
    handler.soundBuffer.loadFromFile(filename);
    handler.maxLivingSounds = maxSounds;

    return _buffers.size() - 1;
}

size_t SoundPlayer::registerFromSamples(const std::vector<sf::Int16>& samples, unsigned int sampleRate, size_t maxSounds)
{
    _buffers.push_back(SoundHandler());
    SoundHandler& handler = _buffers.back();
    handler.soundBuffer.loadFromSamples(samples.data(), samples.size(), 1, sampleRate);
    handler.maxLivingSounds = maxSounds;
    return _buffers.size() - 1;
}

void SoundPlayer::initSynthesizedSFX()
{
    if (_sfxInitialized)
        return;

    _sfxReloadStart  = registerFromSamples(makeDoubleClack(0.055f, 920.0f, 540.0f), SAMPLE_RATE, 6);
    _sfxReloadFinish = registerFromSamples(makeDoubleClack(0.075f, 680.0f, 1380.0f), SAMPLE_RATE, 6);
    _sfxShellLoad    = registerFromSamples(makeMetallicClick(0.075f, 1050.0f, 2100.0f, 44.0f, 0.78f), SAMPLE_RATE, 8);
    _sfxDryFire      = registerFromSamples(makeMetallicClick(0.050f, 1750.0f, 3400.0f, 68.0f, 0.70f), SAMPLE_RATE, 4);
    _sfxFleshHit     = registerFromSamples(makeFleshThud(), SAMPLE_RATE, 10);
    _sfxInitialized  = true;
}

void SoundPlayer::playSFX(SynthSFX sfx, float volume, float pitch)
{
    if (!_sfxInitialized)
        return;

    switch (sfx)
    {
        case SynthSFX::RELOAD_START:  playInstanceOf(_sfxReloadStart,  volume, pitch); break;
        case SynthSFX::RELOAD_FINISH: playInstanceOf(_sfxReloadFinish, volume, pitch); break;
        case SynthSFX::SHELL_LOAD:    playInstanceOf(_sfxShellLoad,    volume, pitch); break;
        case SynthSFX::DRY_FIRE:      playInstanceOf(_sfxDryFire,      volume, pitch); break;
        case SynthSFX::FLESH_HIT:     playInstanceOf(_sfxFleshHit,     volume, pitch); break;
    }
}

void SoundPlayer::playInstanceOf(size_t soundID, float volume, float pitch)
{
    if (soundID >= _buffers.size())
        return;

    SoundHandler& handler = _buffers[soundID];
    handler.update();
    std::list<sf::Sound>& soundList(handler.livingSounds);

    if (soundList.size() >= handler.maxLivingSounds)
    {
        soundList.front().stop();
        soundList.pop_front();
    }

    soundList.push_back(sf::Sound());
    sf::Sound& newSound = soundList.back();
    newSound.setBuffer(handler.soundBuffer);
    newSound.setVolume(volume);
    newSound.setPitch(pitch);
    newSound.play();
}

sf::Sound SoundPlayer::getInstanceOf(size_t soundID)
{
    sf::Sound sound(_buffers[soundID].soundBuffer);
    return sound;
}

void SoundPlayer::stopAll()
{
    for (SoundHandler& handler : _buffers)
    {
        for (sf::Sound& s : handler.livingSounds)
            s.stop();
        handler.livingSounds.clear();
    }
}
