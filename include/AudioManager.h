#pragma once

// Audio subsystem: synthesized music with crossfade, pooled sound effects and
// a pitch/volume-modulated engine loop. Fails gracefully without an audio device.
#include <SFML/Audio.hpp>

#include <cmath>
#include <filesystem>
#include <string>

namespace hca {

enum class Sfx : int {
    Click = 0, Back, Coin, Fuel, Crash, Flip, Land, Jump, LowFuel, Upgrade, Purchase, Win, Unlock, Count
};

class AudioManager {
public:
    bool load(const std::filesystem::path& assetDir);
    void update(float dt, float musicVolume01, float sfxVolume01);

    void playMenuMusic();
    void playRaceMusic();
    void stopMusic();
    void play(Sfx sfx, float pitch = 1.0f, float volumeScale = 1.0f);
    void setEngine(bool active, float rpm01, float load01);

    bool loaded() const { return loaded_; }
    // 0..1 phase-like pulse that follows the active music tempo (for UI accents).
    float musicPulse() const { return 0.5f + 0.5f * std::sin(beatPhase_ * 6.2831853f); }

private:
    void applyMusicState(float dt, float musicVolume01);

    sf::SoundBuffer sfxBuffers_[static_cast<int>(Sfx::Count)];
    bool sfxReady_[static_cast<int>(Sfx::Count)] = {};
    sf::SoundBuffer engineBuffer_;
    bool engineReady_ = false;

    sf::Music menuMusic_, raceMusic_;
    bool menuReady_ = false, raceReady_ = false;
    float menuFade_ = 0.0f, raceFade_ = 0.0f;
    bool wantMenu_ = false, wantRace_ = false;
    float beatPhase_ = 0.0f;

    sf::Sound voices_[16];
    int nextVoice_ = 0;
    sf::Sound engine_;
    float engineVol_ = 0.0f, engineVolTarget_ = 0.0f;
    float sfxVolume_ = 0.75f, musicVolume_ = 0.55f;
    float time_ = 0.0f;
    bool loaded_ = false;
};

} // namespace hca
