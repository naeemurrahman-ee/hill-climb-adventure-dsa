#include "AudioManager.h"

#include "Common.h"

namespace hca {

namespace {
const char* sfxName(Sfx s) {
    switch (s) {
    case Sfx::Click: return "click";
    case Sfx::Back: return "back";
    case Sfx::Coin: return "coin";
    case Sfx::Fuel: return "fuel";
    case Sfx::Crash: return "crash";
    case Sfx::Flip: return "flip";
    case Sfx::Land: return "land";
    case Sfx::Jump: return "jump";
    case Sfx::LowFuel: return "lowfuel";
    case Sfx::Upgrade: return "upgrade";
    case Sfx::Purchase: return "purchase";
    case Sfx::Win: return "win";
    case Sfx::Unlock: return "unlock";
    default: return "click";
    }
}
} // namespace

bool AudioManager::load(const std::filesystem::path& assetDir) {
    const std::filesystem::path dir = assetDir / "sounds";
    std::error_code ec;
    loaded_ = false;
    for (int i = 0; i < static_cast<int>(Sfx::Count); ++i) {
        const auto p = dir / (std::string(sfxName(static_cast<Sfx>(i))) + ".wav");
        sfxReady_[i] = std::filesystem::exists(p, ec) && sfxBuffers_[i].loadFromFile(p.string());
    }
    const auto enginePath = dir / "engine_loop.wav";
    engineReady_ = std::filesystem::exists(enginePath, ec) && engineBuffer_.loadFromFile(enginePath.string());
    if (engineReady_) {
        engine_.setBuffer(engineBuffer_);
        engine_.setLoop(true);
        engine_.setVolume(0.0f);
        engine_.play();
    }
    // Both music tracks play continuously and are crossfaded by volume so
    // switching between menu and race never pops or delays.
    const auto menuPath = dir / "music_menu.wav";
    const auto racePath = dir / "music_race.wav";
    menuReady_ = std::filesystem::exists(menuPath, ec) && menuMusic_.openFromFile(menuPath.string());
    if (menuReady_) {
        menuMusic_.setLoop(true);
        menuMusic_.setVolume(0.0f);
        menuMusic_.play();
    }
    raceReady_ = std::filesystem::exists(racePath, ec) && raceMusic_.openFromFile(racePath.string());
    if (raceReady_) {
        raceMusic_.setLoop(true);
        raceMusic_.setVolume(0.0f);
        raceMusic_.play();
    }
    loaded_ = engineReady_ || menuReady_ || raceReady_;
    for (bool r : sfxReady_) loaded_ = loaded_ || r;
    return loaded_;
}

void AudioManager::playMenuMusic() {
    wantMenu_ = true;
    wantRace_ = false;
}

void AudioManager::playRaceMusic() {
    if (wantRace_ && !wantMenu_) return;
    wantMenu_ = false;
    wantRace_ = true;
    if (raceReady_ && raceMusic_.getStatus() == sf::SoundSource::Playing) {
        // Restart the race track so each run begins with its opening riff.
        raceMusic_.setPlayingOffset(sf::Time::Zero);
    }
}

void AudioManager::stopMusic() {
    wantMenu_ = false;
    wantRace_ = false;
}

void AudioManager::play(Sfx sfx, float pitch, float volumeScale) {
    const int i = static_cast<int>(sfx);
    if (i < 0 || i >= static_cast<int>(Sfx::Count) || !sfxReady_[i]) return;
    sf::Sound& v = voices_[nextVoice_];
    nextVoice_ = (nextVoice_ + 1) % 16;
    v.stop();
    v.setBuffer(sfxBuffers_[i]);
    v.setPitch(clampf(pitch, 0.35f, 3.0f));
    v.setVolume(clampf(sfxVolume_ * volumeScale * 100.0f, 0.0f, 100.0f));
    v.play();
}

void AudioManager::setEngine(bool active, float rpm01, float load01) {
    if (!engineReady_) return;
    const float target = active ? sfxVolume_ * 100.0f * (0.16f + 0.42f * clampf(load01, 0.0f, 1.0f)) : 0.0f;
    const float rpm = clampf(rpm01, 0.0f, 1.0f);
    const float load = clampf(load01, 0.0f, 1.0f);
    engine_.setPitch(0.62f + rpm * 0.95f + load * 0.12f);
    engineVolTarget_ = target;
}

void AudioManager::update(float dt, float musicVolume01, float sfxVolume01) {
    time_ += dt;
    sfxVolume_ = clampf(sfxVolume01, 0.0f, 1.0f);
    // Smoothly approach engine volume target (set in setEngine).
    engineVol_ += (engineVolTarget_ - engineVol_) * expSmooth(9.0f, dt);
    if (engineReady_) engine_.setVolume(clampf(engineVol_, 0.0f, 100.0f));
    applyMusicState(dt, musicVolume01);
}

void AudioManager::applyMusicState(float dt, float musicVolume01) {
    musicVolume_ = clampf(musicVolume01, 0.0f, 1.0f);
    const float step = dt * 2.2f;
    const float menuTarget = wantMenu_ ? 1.0f : 0.0f;
    const float raceTarget = wantRace_ ? 1.0f : 0.0f;
    menuFade_ = approach(menuFade_, menuTarget, step);
    raceFade_ = approach(raceFade_, raceTarget, step);
    if (menuReady_) menuMusic_.setVolume(clampf(menuFade_ * musicVolume_ * 100.0f, 0.0f, 100.0f));
    if (raceReady_) raceMusic_.setVolume(clampf(raceFade_ * musicVolume_ * 100.0f, 0.0f, 100.0f));
    if (wantRace_) beatPhase_ += dt * 1.85f;
    else if (wantMenu_) beatPhase_ += dt * 1.15f;
    beatPhase_ -= std::floor(beatPhase_);
}

} // namespace hca
