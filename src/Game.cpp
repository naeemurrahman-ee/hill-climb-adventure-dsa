#include "Game.h"

#include "GraphicsUtil.h"
#include "VehicleArt.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ostream>
#include <string>
#include <system_error>

namespace hca {

namespace {
const sf::Color kToastGold(255, 204, 86);
const sf::Color kToastRed(255, 126, 112);
const sf::Color kToastGreen(116, 232, 156);
const sf::Color kToastBlue(132, 204, 255);

} // namespace

// ===========================================================================
// Construction / destruction
// ===========================================================================
Game::Game(const std::filesystem::path& exeDir, GameOptions options)
    : exeDir_(exeDir),
      assetDir_(exeDir / "assets"),
      options_(std::move(options)),
      gm_(options_.profileDir.empty() ? exeDir.string() : options_.profileDir),
      ui_(font_),
      physics_(&gameEvents_) {
    // Load the display font (shipped with the game; falls back to a system font).
    const std::filesystem::path fontPath = assetDir_ / "fonts" / "LilitaOne-Regular.ttf";
    fontLoaded_ = font_.loadFromFile(fontPath.string());
    if (!fontLoaded_) fontLoaded_ = font_.loadFromFile("C:/Windows/Fonts/arialbd.ttf");
    if (!fontLoaded_) fontLoaded_ = font_.loadFromFile("C:/Windows/Fonts/arial.ttf");

    configureWindow();
    updateUiView();

    if (options_.enableAudio) audio_.load(assetDir_);
    camera_.setShakeEnabled(gm_.settings.screenShake);

    garageFocus_ = gm_.selectedVehicle();
    upgradeFocus_ = gm_.selectedVehicle();
    envFocus_ = gm_.selectedEnvironment();
    screen_ = Screen::MainMenu;
    nav_.clear();
    background_.reset(gm_.environment(gm_.selectedEnvironment()), 1337u);
    audio_.playMenuMusic();
    refreshToastViews();

    if (!options_.captureDir.empty()) runCaptureScript();
}

Game::~Game() {
    if (window_.isOpen()) window_.close();
}

// ===========================================================================
// Window management
// ===========================================================================
void Game::configureWindow() {
    const bool full = gm_.settings.fullscreen;
    const sf::VideoMode mode = full ? sf::VideoMode::getDesktopMode() : sf::VideoMode(static_cast<unsigned>(VIRTUAL_W),
                                                                                       static_cast<unsigned>(VIRTUAL_H));
    const sf::Uint32 style = full ? static_cast<sf::Uint32>(sf::Style::None)
                                  : static_cast<sf::Uint32>(sf::Style::Titlebar | sf::Style::Resize | sf::Style::Close);
    window_.create(mode, "Hill Climb Adventure", style);
    if (!window_.isOpen()) {
        running_ = false;
        return;
    }
    window_.setVerticalSyncEnabled(options_.enableVsync);
    if (!options_.enableVsync) window_.setFramerateLimit(60);
    window_.setKeyRepeatEnabled(false);

    sf::Image icon;
    if (icon.loadFromFile((assetDir_ / "images" / "icon.png").string()))
        window_.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
}

void Game::updateUiView() {
    const sf::Vector2u sz = window_.getSize();
    if (sz.x == 0 || sz.y == 0) return;
    const float winW = static_cast<float>(sz.x), winH = static_cast<float>(sz.y);
    // Keep the 16:9 virtual canvas aspect-correct and letterboxed.
    const float scale = std::min(winW / VIRTUAL_W, winH / VIRTUAL_H);
    const float vpW = (VIRTUAL_W * scale) / winW;
    const float vpH = (VIRTUAL_H * scale) / winH;
    const float vpX = (1.0f - vpW) * 0.5f, vpY = (1.0f - vpH) * 0.5f;
    uiView_ = sf::View(sf::FloatRect(0.0f, 0.0f, VIRTUAL_W, VIRTUAL_H));
    uiView_.setViewport(sf::FloatRect(vpX, vpY, vpW, vpH));
    viewportPixels_ = sf::FloatRect(vpX * winW, vpY * winH, vpW * winW, vpH * winH);
    window_.setView(uiView_);
}

Vec2 Game::currentMouse() const {
    if (!window_.isOpen()) return {0.0f, 0.0f};
    const sf::Vector2i px = sf::Mouse::getPosition(window_);
    const sf::Vector2f v = window_.mapPixelToCoords(px, uiView_);
    return {v.x, v.y};
}

// ===========================================================================
// Input
// ===========================================================================
void Game::pumpWindowEvents() {
    sf::Event ev;
    while (window_.pollEvent(ev)) {
        switch (ev.type) {
        case sf::Event::Closed:
            running_ = false;
            break;
        case sf::Event::Resized:
            updateUiView();
            break;
        case sf::Event::LostFocus:
            uiInput_.mouseDown = false;
            gasKey_ = false;
            brakeKey_ = false;
            break;
        case sf::Event::MouseButtonPressed:
            if (ev.mouseButton.button == sf::Mouse::Left) {
                uiInput_.mouseDown = true;
                uiInput_.mousePressed = true;
            }
            break;
        case sf::Event::MouseButtonReleased:
            if (ev.mouseButton.button == sf::Mouse::Left) {
                uiInput_.mouseDown = false;
                uiInput_.mouseReleased = true;
            }
            break;
        case sf::Event::KeyPressed:
            handleKeyPress(ev.key);
            break;
        default:
            break;
        }
    }
    uiInput_.mouse = currentMouse();
}

void Game::handleKeyPress(const sf::Event::KeyEvent& key) {
    const sf::Keyboard::Key k = key.code;
    if (k == sf::Keyboard::F11) {
        gm_.settings.fullscreen = !gm_.settings.fullscreen;
        toggleFullscreen();
        gm_.saveSettings();
        audio_.play(Sfx::Click);
        return;
    }
    if (k == sf::Keyboard::Escape || k == sf::Keyboard::P) {
        if (screen_ == Screen::Game) {
            if (phase_ == RunPhase::Playing && !showGameOver_) {
                paused_ = !paused_;
                gasKey_ = brakeKey_ = false;
                uiInput_.mouseDown = false;
                audio_.play(paused_ ? Sfx::Click : Sfx::Back);
            } else if (paused_) {
                paused_ = false;
                audio_.play(Sfx::Back);
            }
        } else if (k == sf::Keyboard::Escape) {
            goBack();
        }
        return;
    }
    if (screen_ == Screen::Game) {
        const bool overReady = showGameOver_ && gameOverAppear_ > 0.8f;
        if (k == sf::Keyboard::R && (paused_ || showGameOver_ || phase_ != RunPhase::Playing)) {
            audio_.play(Sfx::Click);
            restartRun();
            return;
        }
        if ((k == sf::Keyboard::Enter || k == sf::Keyboard::Space) && (overReady || paused_)) {
            audio_.play(Sfx::Click);
            if (paused_) paused_ = false; else restartRun();
            return;
        }
    } else if (screen_ == Screen::MainMenu) {
        if (k == sf::Keyboard::Enter || k == sf::Keyboard::Space) {
            audio_.play(Sfx::Click);
            startRun(gm_.selectedVehicle(), gm_.selectedEnvironment());
        }
    }
}

// ===========================================================================
// Navigation stack
// ===========================================================================
void Game::openSubScreen(Screen sub) {
    nav_.push(screen_);
    screen_ = sub;
    audio_.playMenuMusic();
}

void Game::goBack() {
    audio_.play(Sfx::Back);
    if (screen_ == Screen::Game) return;
    if (!nav_.empty()) {
        screen_ = nav_.top();
        nav_.pop();
    } else {
        screen_ = Screen::MainMenu;
    }
    if (screen_ != Screen::Settings) gm_.save();
}

void Game::goToMainMenu() {
    paused_ = false;
    showGameOver_ = false;
    accumulator_ = 0.0f;
    vehicle_.destroy(physics_);
    physics_.reset(-9.8f);
    groundBody_ = nullptr;
    gameEvents_.clear();
    scheduler_.clear();
    toasts_.clear();
    toastViews_.clear();
    stuntHistory_.clear();
    effects_.clear();
    nav_.clear();
    screen_ = Screen::MainMenu;
    phase_ = RunPhase::Over;
    runFinalized_ = false;
    scriptedGas_ = false;
    garageFocus_ = gm_.selectedVehicle();
    upgradeFocus_ = gm_.selectedVehicle();
    envFocus_ = gm_.selectedEnvironment();
    background_.reset(gm_.environment(gm_.selectedEnvironment()), 1337u);
    audio_.setEngine(false, 0.0f, 0.0f);
    audio_.playMenuMusic();
    gm_.save();
}

void Game::toggleFullscreen() {
    configureWindow();
    updateUiView();
    uiInput_.mouseDown = false;
    uiInput_.mousePressed = false;
    uiInput_.mouseReleased = false;
}

// ===========================================================================
// Run lifecycle
// ===========================================================================
void Game::startRun(int vehicleId, int envId) {
    if (vehicleId < 0 || vehicleId >= VEH_COUNT || !gm_.isVehicleOwned(vehicleId)) vehicleId = gm_.selectedVehicle();
    if (envId < 0 || envId >= ENV_COUNT || !gm_.isEnvironmentUnlocked(envId)) envId = gm_.selectedEnvironment();
    runVehicle_ = vehicleId;
    runEnv_ = envId;
    gm_.selectVehicle(runVehicle_);
    gm_.selectEnvironment(runEnv_);
    const EnvironmentConfig& env = gm_.environment(runEnv_);

    layoutSeed_ = hashU32(env.seed * 2654435761u + (++runSerial_) * 7919u + 0x9E3779B9u) | 1u;
    terrain_.generate(env, layoutSeed_);
    background_.reset(env, layoutSeed_);
    setupPhysicsAndTerrain();

    // Reset run state.
    runFinalized_ = false;
    paused_ = false;
    showGameOver_ = false;
    gameOverAppear_ = 0.0f;
    phase_ = RunPhase::Playing;
    runTime_ = 0.0f;
    scheduledClock_ = 0.0f;
    accumulator_ = 0.0f;
    distance_ = 0.0f;
    runCoins_ = 0;
    flipBonusCoins_ = 0;
    flipsLanded_ = 0;
    flipsThisAir_ = 0;
    pendingFlipsInAir_ = 0;
    pendingFlipBonus_ = 0.0f;
    airTime_ = 0.0f;
    airRotation_ = 0.0f;
    fallSpeed_ = 0.0f;
    outOfFuel_ = false;
    lowFuelWarned_ = false;
    outOfFuelStuckTime_ = 0.0f;
    dustAccum_ = 0.0f;
    smokeAccum_ = 0.0f;
    // Clean the batch state at the start of each run.
    coinPopupBatch_ = 0;
    coinPopupTimer_ = 0.0f;
    summary_ = RunSummary{};
    lastInput_ = VehicleInput{};

    stuntHistory_.clear();
    scheduler_.clear();
    gameEvents_.clear();
    toasts_.clear();
    toastViews_.clear();
    effects_.clear();

    const b2Vec2 p = vehicle_.position();
    camera_.setShakeEnabled(gm_.settings.screenShake);
    camera_.reset({p.x, p.y});
    camera_.update(0.016f, {p.x, p.y}, {0.0f, 0.0f}, true);
    prevAngle_ = vehicle_.angle();
    wasGrounded_ = vehicle_.grounded();
    background_.update(0.016f, camera_.x(), camera_.y());

    nav_.clear();
    screen_ = Screen::Game;
    audio_.playRaceMusic();
    syncEngineAudio();
    addToast(env.name + "  -  reach the flag!", sf::Color(246, 248, 255), 2.6f);
}

void Game::restartRun() {
    scriptedGas_ = false;
    startRun(runVehicle_, runEnv_);
}

void Game::setupPhysicsAndTerrain() {
    const EnvironmentConfig& env = gm_.environment(runEnv_);
    // The vehicle's bodies live in the current Box2D world. Destroy them in
    // that world BEFORE replacing it, otherwise a restart (startRun called
    // directly from pause / game over) would leave dangling body pointers.
    vehicle_.destroy(physics_);
    physics_.reset(env.gravity);
    groundTag_.type = FixtureTag::Ground;
    groundTag_.index = 0;

    b2BodyDef bd;
    bd.type = b2_staticBody;
    bd.position.Set(0.0f, 0.0f);
    groundBody_ = physics_.raw().CreateBody(&bd);

    const b2Vec2* pts = terrain_.chainData();
    const int count = terrain_.chainCount();
    b2ChainShape chain;
    // Ghost vertices extrapolate the slope just beyond each end of the terrain.
    const b2Vec2 prev = 2.0f * pts[0] - pts[1];
    const b2Vec2 next = 2.0f * pts[count - 1] - pts[count - 2];
    chain.CreateChain(pts, count, prev, next);
    b2FixtureDef fd;
    fd.shape = &chain;
    fd.friction = 0.95f;
    fd.restitution = 0.0f;
    fd.filter.categoryBits = CAT_TERRAIN;
    fd.filter.maskBits = CAT_CHASSIS | CAT_WHEEL | CAT_HEAD;
    fd.userData = makeFixtureUserData(&groundTag_);
    groundBody_->CreateFixture(&fd);

    const VehicleConfig& cfg = gm_.vehicle(runVehicle_);
    float restDrop = -1000.0f;
    for (int i = 0; i < 2; ++i) restDrop = std::max(restDrop, cfg.wheelRadius[i] - cfg.wheelY[i]);
    const float startX = 2.0f;
    const b2Vec2 spawn(startX, terrain_.heightAt(startX) + restDrop + 0.06f);
    vehicle_.create(physics_, cfg, gm_.upgradesFor(runVehicle_), spawn);
    generateCollectibles();
}

void Game::generateCollectibles() {
    collectibles_.clear();
    pickupGrid_.clear();
    const EnvironmentConfig& env = gm_.environment(runEnv_);
    const float finish = terrain_.finishX();
    Rng rng(layoutSeed_ ^ 0x5EEDC0DEu);
    int nextId = 0;

    auto add = [&](Collectible::Type type, float x, float y, int value) {
        Collectible c;
        c.type = type;
        c.x = x;
        c.y = y;
        c.value = value;
        c.active = true;
        c.phase = hash01(static_cast<uint32_t>(nextId) * 2654435761u + layoutSeed_) * TAU;
        collectibles_.push_back(c);
        pickupGrid_.insert(nextId, x, y);
        ++nextId;
    };

    // Fuel cans at regular intervals along the course.
    for (float fx = env.fuelSpacing * 0.72f; fx < finish - 26.0f; fx += env.fuelSpacing) {
        const float x = clampf(fx + rng.range(-7.0f, 7.0f), 12.0f, finish - 16.0f);
        add(Collectible::Fuel, x, terrain_.heightAt(x) + 1.12f, 0);
    }

    // Coin arcs that follow the hills, encouraging air time over crests.
    float x = 13.0f;
    while (x < finish - 9.0f) {
        const int count = rng.rangeInt(3, 5);
        const float spacing = 1.15f;
        const float base = rng.range(0.92f, 1.22f);
        const float arc = rng.range(0.35f, 0.72f);
        for (int k = 0; k < count; ++k) {
            const float cx = x + static_cast<float>(k) * spacing;
            if (cx > finish - 6.0f) break;
            const float t = count > 1 ? static_cast<float>(k) / static_cast<float>(count - 1) : 0.5f;
            const float cy = terrain_.heightAt(cx) + base + std::sin(t * PI) * arc;
            add(Collectible::Coin, cx, cy, 10);
        }
        x += static_cast<float>(count) * spacing + rng.range(5.0f, 9.0f);
    }
}

// ===========================================================================
// Fixed-step simulation
// ===========================================================================
void Game::stepGameplay(float dt) {
    runTime_ += dt;
    const bool playing = phase_ == RunPhase::Playing;

    // Read keyboard + on-screen pedals.
    VehicleInput in;
    if (playing) {
        gasKey_ = sf::Keyboard::isKeyPressed(sf::Keyboard::D) || sf::Keyboard::isKeyPressed(sf::Keyboard::Right);
        brakeKey_ = sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::Left);
        in.accelerate = gasKey_ || ui_.gasPedalHeld();
        in.brake = brakeKey_ || ui_.brakePedalHeld();
        if (scriptedGas_) { in.accelerate = true; in.brake = false; }
        if (scriptedBrake_) { in.accelerate = false; in.brake = true; }
        if (autopilot_) {
            // Verification pilot (capture mode only): full throttle on the
            // ground, and in the air uses gas/brake reaction torque to keep the
            // chassis level for landing. This mirrors how a human counter-steers.
            const float ang = vehicle_.angle();
            const float av = vehicle_.angularVelocity();
            in.accelerate = false;
            in.brake = false;
            const float predicted = normAngle(ang + av * (vehicle_.grounded() ? 0.26f : 0.36f));
            if (!vehicle_.grounded()) {
                if (predicted > 0.09f) {
                    in.brake = true;      // nose up -> brake pitches it forward
                } else if (predicted < -0.09f) {
                    in.accelerate = true; // nose down -> gas lifts it back
                }
            } else if (predicted > 0.40f) {
                in.brake = true;          // quench an excessive wheelie early
            } else {
                in.accelerate = true;
            }
        }
    } else {
        gasKey_ = false;
        brakeKey_ = false;
    }
    lastInput_ = in;

    const bool hasFuel = vehicle_.fuel() > 0.0f;
    const bool engineOn = playing && hasFuel;
    if (playing) vehicle_.consumeFuel(dt, in.accelerate || in.brake);
    vehicle_.updateControls(in, engineOn, dt);

    physics_.step(dt);
    vehicle_.postStep(physics_);

    if (phase_ == RunPhase::Playing) {
        collectPickups();
        coinPopupTimer_ = std::max(0.0f, coinPopupTimer_ - dt);
        processGameEvents();
    }
    if (phase_ == RunPhase::Playing) {
        const float x = vehicle_.position().x;
        distance_ = clampf(std::max(distance_, x), 0.0f, terrain_.finishX());
        updateAirAndFlips(dt);

        // Fuel state warnings + out-of-fuel game over.
        const float ff = vehicle_.fuelFraction();
        if (vehicle_.fuel() <= 0.0f) {
            if (!outOfFuel_) {
                outOfFuel_ = true;
                const b2Vec2 p = vehicle_.position();
                audio_.play(Sfx::LowFuel, 0.78f, 1.0f);
                effects_.popup("OUT OF FUEL!", {p.x, p.y + 1.5f}, sf::Color(255, 142, 92));
                addToast("Out of fuel! The engine has stalled.", kToastRed, 2.6f);
            }
            if (vehicle_.speedMps() < 0.55f) outOfFuelStuckTime_ += dt;
            else outOfFuelStuckTime_ = std::max(0.0f, outOfFuelStuckTime_ - dt * 0.5f);
            if (outOfFuelStuckTime_ > 1.5f) handleOutOfFuelGameOver();
        } else {
            if (!lowFuelWarned_ && ff < 0.22f) {
                lowFuelWarned_ = true;
                audio_.play(Sfx::LowFuel, 0.95f, 0.8f);
                addToast("Low fuel - grab a green jerrycan!", sf::Color(255, 178, 88), 2.6f);
                schedule(6.0f, ScheduledEvent::LowFuelTick);
            }
            if (lowFuelWarned_ && ff > 0.34f) lowFuelWarned_ = false;
        }

        if (phase_ == RunPhase::Playing && vehicle_.position().x >= terrain_.finishX()) handleFinish();
        if (phase_ == RunPhase::Playing) emitDriveEffects(dt);
    }

    tickScheduler(dt);
}

void Game::collectPickups() {
    const VehicleConfig& cfg = gm_.vehicle(runVehicle_);
    const b2Vec2 chassis = vehicle_.position();
    const float px = chassis.x;
    const float py = chassis.y + cfg.bodyYOffset;
    const float reachX = std::max(cfg.bodyHalfW, 1.0f) + 1.0f;
    const float reachY = 2.2f;
    pickupGrid_.query(px - reachX, py - reachY, px + reachX, py + reachY, [&](int id) {
        if (id < 0 || id >= static_cast<int>(collectibles_.size())) return;
        const Collectible& c = collectibles_[static_cast<std::size_t>(id)];
        if (!c.active) return;
        const float r = c.type == Collectible::Fuel ? 1.55f : 1.38f;
        const float dx = c.x - px, dy = c.y - py;
        if (dx * dx + dy * dy > r * r) return;
        GameEvent ev;
        ev.type = c.type == Collectible::Fuel ? GameEventType::FuelPickup : GameEventType::CoinPickup;
        ev.intValue = id;
        ev.position = {c.x, c.y};
        gameEvents_.enqueue(ev);
    });
}

void Game::processGameEvents() {
    const sf::Color gold(255, 208, 86);
    // Coins from one arc are swallowed over several physics steps. Batch them
    // into a single floating popup (flushed once pickups pause for a moment) so
    // the screen stays readable while the HUD coin counter still ticks for
    // every coin.
    auto flushCoinPopup = [&]() {
        if (coinPopupBatch_ <= 0) return;
        effects_.popup("+" + std::to_string(coinPopupBatch_), {coinPopupPos_.x, coinPopupPos_.y + 0.85f}, gold);
        coinPopupBatch_ = 0;
        coinPopupTimer_ = 0.0f;
    };
    while (!gameEvents_.empty()) {
        GameEvent ev = gameEvents_.dequeue();
        switch (ev.type) {
        case GameEventType::CoinPickup: {
            const int id = ev.intValue;
            if (id < 0 || id >= static_cast<int>(collectibles_.size())) break;
            Collectible& c = collectibles_[static_cast<std::size_t>(id)];
            if (!c.active) break;
            c.active = false;
            const int value = c.value > 0 ? c.value : 10;
            runCoins_ += value;
            audio_.play(Sfx::Coin, 0.92f + 0.035f * static_cast<float>(id % 7), 0.72f);
            effects_.coinBurst({c.x, c.y}, sf::Color(255, 208, 86));
            coinPopupBatch_ += value;
            coinPopupPos_ = {c.x, c.y};
            coinPopupTimer_ = 0.24f;
            break;
        }
        case GameEventType::FuelPickup: {
            flushCoinPopup();
            const int id = ev.intValue;
            if (id < 0 || id >= static_cast<int>(collectibles_.size())) break;
            Collectible& c = collectibles_[static_cast<std::size_t>(id)];
            if (!c.active) break;
            c.active = false;
            const float added = vehicle_.pickupFuelAmount();
            vehicle_.addFuel(added);
            audio_.play(Sfx::Fuel, 1.0f, 0.9f);
            effects_.fuelBurst({c.x, c.y});
            effects_.popup("FUEL +" + formatInt(static_cast<int>(added + 0.5f)) + " L", {c.x, c.y + 1.75f}, kToastGreen);
            if (vehicle_.fuel() > 0.0f) {
                outOfFuel_ = false;
                outOfFuelStuckTime_ = 0.0f;
                if (vehicle_.fuelFraction() > 0.34f) lowFuelWarned_ = false;
            }
            break;
        }
        case GameEventType::Crash:
            flushCoinPopup();
            if (phase_ == RunPhase::Playing) handleCrash(ev);
            break;
        }
    }
    if (coinPopupTimer_ <= 0.0f) flushCoinPopup();
}

void Game::updateAirAndFlips(float dt) {
    const bool grounded = vehicle_.grounded();
    const float ang = vehicle_.angle();
    const float dAng = normAngle(ang - prevAngle_);
    prevAngle_ = ang;
    const b2Vec2 vel = vehicle_.velocity();

    if (!grounded) {
        if (wasGrounded_ && vel.y > 1.8f)
            audio_.play(Sfx::Jump, clampf(0.9f + vel.y * 0.03f, 0.85f, 1.35f), 0.35f);
        airTime_ += dt;
        airRotation_ += dAng;
        fallSpeed_ = std::min(fallSpeed_, vel.y);
        // Every full 2*PI of rotation while airborne scores a flip.
        while (std::fabs(airRotation_) >= TAU) {
            const float sign = airRotation_ > 0.0f ? 1.0f : -1.0f;
            airRotation_ -= sign * TAU;
            ++flipsLanded_;
            ++flipsThisAir_;
            const int bonus = 60 + 20 * (flipsThisAir_ - 1);
            flipBonusCoins_ += bonus;
            const b2Vec2 p = vehicle_.position();
            const std::string label = (flipsThisAir_ > 1 ? "FLIP x" + std::to_string(flipsThisAir_) : std::string("FLIP!"))
                                      + "  +" + std::to_string(bonus);
            effects_.popup(label, {p.x, p.y + 1.25f}, kToastGold);
            effects_.coinBurst({p.x, p.y + 0.35f}, sf::Color(255, 208, 86));
            if (flipsThisAir_ >= 2) effects_.confetti(20, {640.0f, 110.0f}, 440.0f);
            audio_.play(Sfx::Flip, clampf(0.96f + 0.09f * static_cast<float>(flipsThisAir_ - 1), 0.9f, 1.7f), 0.85f);
            stuntHistory_.push(label);
        }
    } else {
        if (!wasGrounded_ && airTime_ > 0.12f) handleLanding();
        // A fresh touch resets the rotation/flip combo state; a new jump starts clean.
        airTime_ = 0.0f;
        airRotation_ = 0.0f;
        flipsThisAir_ = 0;
        fallSpeed_ = 0.0f;
    }
    wasGrounded_ = grounded;
}

void Game::handleLanding() {
    const float impact = -fallSpeed_;
    const EnvironmentConfig& env = gm_.environment(runEnv_);
    const float power = clampf(impact / 9.0f, 0.35f, 1.6f);
    const int count = static_cast<int>(clampf(impact * 1.2f, 2.0f, 12.0f));
    const b2Vec2 rear = vehicle_.wheelPosition(0);
    const b2Vec2 front = vehicle_.wheelPosition(1);
    const b2Vec2 v = vehicle_.velocity();
    effects_.dust({rear.x, rear.y - vehicle_.wheelRadius(0) * 0.6f}, {v.x, v.y}, -1.0f, env.dust, count / 2 + 1, power);
    effects_.dust({front.x, front.y - vehicle_.wheelRadius(1) * 0.6f}, {v.x, v.y}, 1.0f, env.dust, count / 2 + 1, power);
    if (impact > 4.2f) {
        audio_.play(Sfx::Land, clampf(0.78f + impact * 0.045f, 0.72f, 1.5f), clampf(0.42f + impact * 0.055f, 0.4f, 1.0f));
        camera_.addShake(clampf(impact * 1.05f, 2.0f, 12.0f), 0.32f);
    }
    if (impact > 10.0f) effects_.popup("HEAVY LANDING", {front.x, front.y + 1.4f}, sf::Color(255, 240, 220));
}

void Game::handleCrash(const GameEvent& ev) {
    (void)ev;
    if (phase_ != RunPhase::Playing) return;
    phase_ = RunPhase::Crashed;
    paused_ = false;
    const b2Vec2 p = vehicle_.position();
    const EnvironmentConfig& env = gm_.environment(runEnv_);
    audio_.play(Sfx::Crash, 0.92f, 1.0f);
    camera_.addShake(15.0f, 0.55f);
    effects_.sparks({p.x, p.y + 0.35f}, 26, sf::Color(255, 168, 60));
    effects_.smoke({p.x, p.y + 0.35f}, 1.45f, sf::Color(196, 194, 204), 135.0f);
    effects_.dust({p.x, p.y + 0.2f}, {0.0f, 1.0f}, 0.0f, env.dust, 10, 1.25f);
    effects_.popup("WIPEOUT!", {p.x, p.y + 1.55f}, kToastRed);
    addToast("Wipeout! That one is going to leave a mark.", kToastRed, 2.5f);
    syncEngineAudio();
    schedule(1.65f, ScheduledEvent::ShowGameOver);
}

void Game::handleOutOfFuelGameOver() {
    if (phase_ != RunPhase::Playing) return;
    phase_ = RunPhase::Crashed;
    const b2Vec2 p = vehicle_.position();
    audio_.play(Sfx::LowFuel, 0.72f, 1.0f);
    effects_.smoke({p.x, p.y + 0.4f}, 1.15f, sf::Color(204, 204, 214), 120.0f);
    effects_.popup("OUT OF FUEL", {p.x, p.y + 1.5f}, sf::Color(255, 150, 94));
    addToast("Ran dry! Refuel at every jerrycan.", kToastRed, 2.5f);
    syncEngineAudio();
    schedule(1.45f, ScheduledEvent::ShowGameOver);
}

void Game::handleFinish() {
    if (phase_ != RunPhase::Playing) return;
    phase_ = RunPhase::Finished;
    distance_ = terrain_.finishX();
    lastInput_ = VehicleInput{};
    const b2Vec2 p = vehicle_.position();
    effects_.confetti(180, {640.0f, 40.0f}, 820.0f);
    effects_.popup("FINISH!", {p.x, p.y + 1.7f}, kToastGold);
    audio_.play(Sfx::Win, 1.0f, 1.0f);
    camera_.addShake(4.0f, 0.3f);
    addToast("Course conquered!  +300 completion bonus", kToastGold, 3.0f);
    if (stuntHistory_.size() >= 2) addToast("Stunt streak x" + std::to_string(stuntHistory_.size()), kToastBlue, 2.6f);
    syncEngineAudio();
    schedule(1.6f, ScheduledEvent::ShowGameOver);
}

void Game::emitDriveEffects(float dt) {
    if (!vehicle_.grounded()) return;
    const EnvironmentConfig& env = gm_.environment(runEnv_);
    const b2Vec2 v = vehicle_.velocity();
    const float speed = vehicle_.speedMps();
    if (speed < 1.4f) return;
    const float throttle = std::fabs(vehicle_.throttle());
    const float factor = clampf(speed / 8.0f, 0.2f, 1.5f) * (0.55f + throttle);
    dustAccum_ += dt * (5.0f * factor);
    const float dir = v.x >= 0.0f ? -1.0f : 1.0f;
    while (dustAccum_ >= 1.0f) {
        dustAccum_ -= 1.0f;
        const b2Vec2 rw = vehicle_.wheelPosition(0);
        effects_.dust({rw.x, rw.y - vehicle_.wheelRadius(0) * 0.55f}, {v.x, v.y}, dir, env.dust, 1,
                      clampf(0.55f + speed / 18.0f, 0.55f, 1.25f));
    }
    if (throttle > 0.55f && speed > 2.5f) {
        smokeAccum_ += dt * 2.4f;
        while (smokeAccum_ >= 1.0f) {
            smokeAccum_ -= 1.0f;
            const b2Vec2 rw = vehicle_.wheelPosition(0);
            effects_.smoke({rw.x, rw.y - 0.1f}, 0.42f,
                           env.snowfall ? sf::Color(226, 236, 248) : sf::Color(120, 108, 98), env.snowfall ? 70.0f : 56.0f);
        }
    } else {
        smokeAccum_ = 0.0f;
    }
}

// ===========================================================================
// Timed event scheduler (priority queue)
// ===========================================================================
void Game::schedule(float delay, ScheduledEvent::Kind kind, int value) {
    ScheduledEvent e;
    e.due = scheduledClock_ + std::max(0.0f, delay);
    e.kind = kind;
    e.value = value;
    scheduler_.push(e);
}

void Game::tickScheduler(float dt) {
    scheduledClock_ += dt;
    while (!scheduler_.empty() && scheduler_.top().due <= scheduledClock_) {
        const ScheduledEvent e = scheduler_.pop();
        switch (e.kind) {
        case ScheduledEvent::ShowGameOver:
            if (screen_ == Screen::Game && !showGameOver_ && phase_ != RunPhase::Playing) {
                finalizeRun();
                phase_ = RunPhase::Over;
                showGameOver_ = true;
                gameOverAppear_ = 0.0f;
                paused_ = false;
                lastInput_ = VehicleInput{};
                syncEngineAudio();
            }
            break;
        case ScheduledEvent::LowFuelTick:
            if (screen_ == Screen::Game && phase_ == RunPhase::Playing && !outOfFuel_ && vehicle_.fuelFraction() < 0.26f) {
                audio_.play(Sfx::LowFuel, 1.0f, 0.65f);
                addToast("Fuel critically low - find a green can!", sf::Color(255, 172, 96), 2.2f);
                schedule(6.5f, ScheduledEvent::LowFuelTick);
            }
            break;
        case ScheduledEvent::Tip:
            break;
        }
    }
}

// ===========================================================================
// Run finalisation, achievements
// ===========================================================================
void Game::finalizeRun() {
    if (runFinalized_) return;
    runFinalized_ = true;
    const uint32_t before = achievementMask();
    summary_ = gm_.finalizeRun(distance_, runCoins_, flipBonusCoins_, flipsLanded_, phase_ == RunPhase::Finished);
    checkUnlocksAndAchievements();
    announceNewAchievements(before);
    if (summary_.newBest) addToast("NEW BEST: " + formatInt(static_cast<int>(summary_.distance)) + " m!", kToastGold, 3.2f);
    addToast("+" + formatInt(summary_.totalRewards) + " coins banked", kToastGold, 2.8f);
}

uint32_t Game::achievementMask() const {
    uint32_t mask = 0;
    int i = 0;
    for (const AchievementDef& def : gm_.achievementDefs()) {
        if (gm_.hasAchievement(def.key)) mask |= (1u << i);
        ++i;
    }
    return mask;
}

void Game::announceNewAchievements(uint32_t beforeMask) {
    const uint32_t after = achievementMask();
    bool any = false;
    int i = 0;
    for (const AchievementDef& def : gm_.achievementDefs()) {
        const uint32_t bit = (1u << i);
        if ((after & bit) && !(beforeMask & bit)) {
            addToast("Achievement unlocked: " + def.name, kToastGold, 3.4f);
            any = true;
        }
        ++i;
    }
    if (any) audio_.play(Sfx::Unlock, 1.0f, 0.9f);
}

void Game::checkUnlocksAndAchievements() {
    if (gm_.unlockedEnvironmentCount() >= 3) gm_.unlockAchievement("globe_trotter");
    if (gm_.ownedVehicleCount() >= 3) gm_.unlockAchievement("fleet_owner");
    bool master = false;
    for (int id : gm_.vehicleOrder()) {
        if (!gm_.isVehicleOwned(id)) continue;
        for (int t = 0; t < 3; ++t)
            if (gm_.upgradeLevel(id, static_cast<UpgradeType>(t)) >= gm_.maxUpgradeLevel()) master = true;
    }
    if (master) gm_.unlockAchievement("master_tuner");
}

// ===========================================================================
// HUD model, toasts, feedback
// ===========================================================================
HudModel Game::buildHudModel() const {
    HudModel hud;
    const float fuel = vehicle_.isCreated() ? vehicle_.fuelFraction() : 0.0f;
    hud.env = &gm_.environment(runEnv_);
    hud.vehicle = &gm_.vehicle(runVehicle_);
    hud.distance = distance_;
    hud.finish = terrain_.finishX();
    hud.coins = runCoins_ + flipBonusCoins_;
    hud.fuel01 = fuel;
    hud.speedKmh = vehicle_.isCreated() ? vehicle_.speedKmh() : 0.0f;
    hud.flips = flipsLanded_;
    hud.paused = paused_;
    hud.playing = phase_ == RunPhase::Playing && !paused_ && !showGameOver_;
    hud.outOfFuel = outOfFuel_;
    hud.lowFuel = !outOfFuel_ && (lowFuelWarned_ || fuel < 0.2f);
    hud.accelerating = hud.playing && lastInput_.accelerate;
    hud.braking = hud.playing && lastInput_.brake;
    hud.airTime = airTime_;
    return hud;
}

void Game::addToast(const std::string& text, sf::Color color, float life) {
    Toast t;
    t.text = text;
    t.color = color;
    t.life = std::max(0.1f, life);
    t.maxLife = t.life;
    toasts_.push_back(std::move(t));
    while (toasts_.size() > 6) toasts_.pop_front();
    refreshToastViews();
}

void Game::updateToasts(float dt) {
    if (toasts_.empty()) {
        if (!toastViews_.empty()) toastViews_.clear();
        return;
    }
    const float fadeTime = 0.42f;
    toasts_.forEach([dt, fadeTime](Toast& t) {
        t.life -= dt;
        (void)fadeTime;
    });
    toasts_.removeIf([](const Toast& t) { return t.life <= 0.0f; });
    refreshToastViews();
}

void Game::refreshToastViews() {
    toastViews_.clear();
    toasts_.forEach([this](const Toast& t) {
        ToastView v;
        v.text = t.text;
        v.color = t.color;
        v.alpha = clampf(t.life / 0.42f, 0.0f, 1.0f);
        if (t.life > t.maxLife - 0.14f) v.alpha = std::min(v.alpha, clampf((t.maxLife - t.life) / 0.14f, 0.15f, 1.0f));
        toastViews_.push_front(v);
    });
}

void Game::syncEngineAudio() {
    const bool active = screen_ == Screen::Game && phase_ == RunPhase::Playing && !paused_ && !showGameOver_ &&
                        vehicle_.isCreated() && vehicle_.fuel() > 0.0f;
    if (!active) {
        audio_.setEngine(false, 0.0f, 0.0f);
        return;
    }
    const float rpm = clampf(vehicle_.normalizedSpeed() * 0.68f + std::fabs(vehicle_.throttle()) * 0.34f +
                                 vehicle_.wheelOmega() * 0.006f, 0.0f, 1.0f);
    audio_.setEngine(true, rpm, vehicle_.engineLoad());
}

// ===========================================================================
// Frame update / render
// ===========================================================================
void Game::update(float dt) {
    frameDt_ = clampf(dt, 0.0f, 0.1f);
    time_ += frameDt_;
    updateToasts(frameDt_);

    if (screen_ == Screen::Game) {
        if (!paused_) {
            accumulator_ += std::min(frameDt_, 0.1f);
            int steps = 0;
            while (accumulator_ >= FIXED_DT && steps < 5) {
                stepGameplay(FIXED_DT);
                accumulator_ -= FIXED_DT;
                ++steps;
            }
            if (steps >= 5) accumulator_ = 0.0f;
            if (vehicle_.isCreated()) {
                const b2Vec2 p = vehicle_.position();
                const b2Vec2 v = vehicle_.velocity();
                camera_.update(frameDt_, {p.x, p.y}, {v.x, v.y}, vehicle_.grounded());
                background_.update(frameDt_, camera_.x(), camera_.y());
            }
            effects_.update(frameDt_);
            if (showGameOver_) gameOverAppear_ = std::min(1.0f, gameOverAppear_ + frameDt_ / 0.36f);
        }
    } else {
        wheelSpin_ += frameDt_ * 1.7f;
    }

    syncEngineAudio();
    audio_.update(frameDt_, gm_.settings.musicVolume / 100.0f, gm_.settings.sfxVolume / 100.0f);
}

void Game::render() {
    if (!window_.isOpen()) return;
    window_.setView(uiView_);
    window_.clear(sf::Color(8, 12, 26));

    ui_.beginFrame(window_, uiInput_, frameDt_);
    switch (screen_) {
    case Screen::MainMenu:
        ui_.drawMainMenu(gm_, time_, audio_.musicPulse());
        break;
    case Screen::VehicleSelect:
        ui_.drawVehicleSelect(gm_, time_, garageFocus_, wheelSpin_);
        break;
    case Screen::Upgrades:
        ui_.drawUpgrades(gm_, time_, upgradeFocus_, wheelSpin_);
        break;
    case Screen::EnvironmentSelect:
        ui_.drawEnvironmentSelect(gm_, time_, audio_.musicPulse(), envFocus_);
        break;
    case Screen::Leaderboard:
        ui_.drawLeaderboard(gm_, time_);
        break;
    case Screen::Settings:
        if (ui_.drawSettings(gm_.settings, time_)) gm_.saveSettings();
        break;
    case Screen::Game:
        renderWorld();
        break;
    case Screen::GameOver:
        renderWorld();
        ui_.drawGameOver(summary_, gm_.environment(summary_.environment), gm_.vehicle(summary_.vehicle), gameOverAppear_, time_);
        break;
    }

    const UiEvent ev = ui_.event();
    if (ev.action != ACT_None) handleUiEvent(ev);
    // In capture mode read the back buffer before it is swapped to the screen,
    // so the PNG matches the frame that was just drawn.
    if (!pendingCapture_.empty()) {
        captureFrame(pendingCapture_);
        pendingCapture_.clear();
    }
    window_.display();
}

void Game::renderWorld() {
    background_.draw(window_, time_);
    terrain_.draw(window_, camera_, font_, time_);
    drawCollectibles();
    if (vehicle_.isCreated()) VehicleArt::draw(window_, camera_, vehicle_, time_);
    effects_.draw(window_, camera_, font_);

    const HudModel hud = buildHudModel();
    ui_.drawHud(hud, toastViews_, time_);
    if (paused_) ui_.drawPause(time_);
    if (showGameOver_) {
        ui_.drawGameOver(summary_, gm_.environment(summary_.environment), gm_.vehicle(summary_.vehicle), gameOverAppear_, time_);
    }
}

void Game::drawCollectibles() {
    sf::RenderTarget& rt = window_;
    const float s = camera_.scale();
    for (const Collectible& c : collectibles_) {
        if (!c.active) continue;
        const float bob = std::sin(time_ * 2.8f + c.phase) * 0.10f;
        const Vec2 sp = camera_.worldToScreen({c.x, c.y + bob});
        if (sp.x < -60.0f || sp.x > VIRTUAL_W + 60.0f || sp.y < -60.0f || sp.y > VIRTUAL_H + 60.0f) continue;

        if (c.type == Collectible::Coin) {
            const float r = 0.235f * s;
            // Soft golden halo.
            sf::CircleShape glow(r * 1.85f, 20);
            glow.setOrigin(r * 1.85f, r * 1.85f);
            glow.setPosition(sp.x, sp.y);
            glow.setFillColor(sf::Color(255, 214, 96, 34));
            rt.draw(glow);
            // Squash horizontally to fake a spinning coin.
            const float width = 0.26f + 0.74f * std::fabs(std::cos(time_ * 4.3f + c.phase));
            sf::CircleShape rim(r, 26);
            rim.setOrigin(r, r);
            rim.setPosition(sp.x, sp.y);
            rim.setScale(width, 1.0f);
            rim.setFillColor(sf::Color(158, 96, 20));
            rt.draw(rim);
            sf::CircleShape face(r * 0.84f, 26);
            face.setOrigin(r * 0.84f, r * 0.84f);
            face.setPosition(sp.x, sp.y);
            face.setScale(width, 1.0f);
            face.setFillColor(sf::Color(255, 202, 62));
            face.setOutlineThickness(std::max(1.0f, r * 0.09f));
            face.setOutlineColor(sf::Color(255, 238, 164, 205));
            rt.draw(face);
            sf::CircleShape core(r * 0.34f, 12);
            core.setOrigin(r * 0.34f, r * 0.34f);
            core.setPosition(sp.x, sp.y);
            core.setScale(width, 1.0f);
            core.setFillColor(sf::Color(255, 246, 204, 235));
            rt.draw(core);
        } else {
            const float w = 0.56f * s, h = 0.72f * s;
            const float pulse = 0.5f + 0.5f * std::sin(time_ * 3.6f + c.phase);
            const float ringR = std::max(w, h) * (0.92f + 0.06f * pulse);
            sf::CircleShape ring(ringR, 30);
            ring.setOrigin(ringR, ringR);
            ring.setPosition(sp.x, sp.y);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(2.2f);
            ring.setOutlineColor(sf::Color(128, 242, 158, static_cast<sf::Uint8>(46.0f + 86.0f * pulse)));
            rt.draw(ring);
            // Jerrycan body.
            drawRoundedRect(rt, {sp.x - w * 0.5f, sp.y - h * 0.40f, w, h * 0.84f}, w * 0.22f, sf::Color(196, 60, 50),
                            sf::Color(88, 22, 20), 2.0f);
            // Top handle / cap.
            drawRoundedRect(rt, {sp.x - w * 0.34f, sp.y - h * 0.56f, w * 0.68f, h * 0.17f}, w * 0.08f, sf::Color(126, 32, 28),
                            sf::Color(70, 16, 16), 1.5f);
            drawRoundedRect(rt, {sp.x - w * 0.22f, sp.y - h * 0.62f, w * 0.44f, h * 0.10f}, w * 0.05f, sf::Color(152, 168, 164));
            // Label band + droplet icon.
            drawRoundedRect(rt, {sp.x - w * 0.32f, sp.y - h * 0.14f, w * 0.64f, h * 0.42f}, w * 0.10f, sf::Color(255, 246, 220));
            ui_.drawIcon(ICON_Fuel, sp.x, sp.y + h * 0.07f, w * 0.21f, sf::Color(54, 150, 86));
        }
    }
}

// ===========================================================================
// UI event handling (emitted by the immediate-mode UI during render)
// ===========================================================================
void Game::handleUiEvent(const UiEvent& ev) {
    const int payload = ev.payload;
    switch (ev.action) {
    case ACT_Play:
        audio_.play(Sfx::Click);
        startRun(gm_.selectedVehicle(), gm_.selectedEnvironment());
        break;
    case ACT_OpenGarage:
        audio_.play(Sfx::Click);
        garageFocus_ = gm_.selectedVehicle();
        openSubScreen(Screen::VehicleSelect);
        break;
    case ACT_OpenUpgrades:
        audio_.play(Sfx::Click);
        upgradeFocus_ = gm_.selectedVehicle();
        openSubScreen(Screen::Upgrades);
        break;
    case ACT_OpenEnvironments:
        audio_.play(Sfx::Click);
        envFocus_ = gm_.selectedEnvironment();
        openSubScreen(Screen::EnvironmentSelect);
        break;
    case ACT_OpenRecords:
        audio_.play(Sfx::Click);
        openSubScreen(Screen::Leaderboard);
        break;
    case ACT_OpenSettings:
        audio_.play(Sfx::Click);
        openSubScreen(Screen::Settings);
        break;
    case ACT_Back:
        goBack();
        break;
    case ACT_Exit:
        audio_.play(Sfx::Back);
        running_ = false;
        break;
    case ACT_StartRace: {
        int veh = gm_.selectedVehicle();
        int env = gm_.selectedEnvironment();
        if (screen_ == Screen::VehicleSelect) {
            veh = (payload >= 0 && payload < VEH_COUNT) ? payload : garageFocus_;
            if (!gm_.isVehicleOwned(veh)) { audio_.play(Sfx::Back); break; }
        } else if (screen_ == Screen::EnvironmentSelect) {
            env = (payload >= 0 && payload < ENV_COUNT) ? payload : envFocus_;
            if (!gm_.isEnvironmentUnlocked(env)) { audio_.play(Sfx::Back); break; }
        }
        audio_.play(Sfx::Click);
        startRun(veh, env);
        break;
    }
    case ACT_Pause:
        if (screen_ == Screen::Game && phase_ == RunPhase::Playing && !showGameOver_) {
            paused_ = !paused_;
            uiInput_.mouseDown = false;
            audio_.play(paused_ ? Sfx::Click : Sfx::Back);
        }
        break;
    case ACT_Resume:
        if (paused_) {
            paused_ = false;
            audio_.play(Sfx::Click);
        }
        break;
    case ACT_Restart:
        if (screen_ == Screen::Game) {
            audio_.play(Sfx::Click);
            restartRun();
        }
        break;
    case ACT_MainMenu:
        audio_.play(Sfx::Back);
        goToMainMenu();
        break;
    case ACT_FocusVehicle:
        if (payload >= 0 && payload < VEH_COUNT) garageFocus_ = payload;
        audio_.play(Sfx::Click, 1.0f, 0.6f);
        break;
    case ACT_PrevVehicle: {
        int& focus = (screen_ == Screen::Upgrades) ? upgradeFocus_ : garageFocus_;
        focus = (focus + VEH_COUNT - 1) % VEH_COUNT;
        audio_.play(Sfx::Click, 0.95f, 0.7f);
        break;
    }
    case ACT_NextVehicle: {
        int& focus = (screen_ == Screen::Upgrades) ? upgradeFocus_ : garageFocus_;
        focus = (focus + 1) % VEH_COUNT;
        audio_.play(Sfx::Click, 1.05f, 0.7f);
        break;
    }
    case ACT_SelectVehicle:
        if (payload >= 0 && payload < VEH_COUNT && gm_.isVehicleOwned(payload)) {
            gm_.selectVehicle(payload);
            upgradeFocus_ = payload;
            garageFocus_ = payload;
            audio_.play(Sfx::Click);
            addToast(gm_.vehicle(payload).name + " selected for the next run.", kToastGreen, 2.2f);
        } else {
            audio_.play(Sfx::Back);
        }
        break;
    case ACT_BuyVehicle:
        if (payload >= 0 && payload < VEH_COUNT && !gm_.isVehicleOwned(payload)) {
            const uint32_t before = achievementMask();
            if (gm_.buyVehicle(payload)) {
                audio_.play(Sfx::Purchase);
                garageFocus_ = payload;
                upgradeFocus_ = payload;
                addToast("Purchased " + gm_.vehicle(payload).name + "! It is ready to race.", kToastGold, 2.8f);
                checkUnlocksAndAchievements();
                announceNewAchievements(before);
            } else {
                audio_.play(Sfx::Back);
                addToast("Not enough coins for " + gm_.vehicle(payload).name + ".", kToastRed, 2.2f);
            }
        }
        break;
    case ACT_Upgrade:
        if (payload >= 0 && payload < 3) {
            const UpgradeType type = static_cast<UpgradeType>(payload);
            const int vid = upgradeFocus_;
            const uint32_t before = achievementMask();
            if (gm_.buyUpgrade(vid, type)) {
                audio_.play(Sfx::Upgrade);
                static const char* names[3] = {"Engine", "Suspension", "Fuel System"};
                addToast(std::string(names[payload]) + " upgraded to LV " + std::to_string(gm_.upgradeLevel(vid, type)) + "!",
                         kToastGreen, 2.2f);
                checkUnlocksAndAchievements();
                announceNewAchievements(before);
            } else {
                audio_.play(Sfx::Back);
                addToast(gm_.isVehicleOwned(vid) ? "Not enough coins for that upgrade." : "Buy this vehicle in the Garage first.",
                         kToastRed, 2.2f);
            }
        }
        break;
    case ACT_FocusEnvironment:
        if (payload >= 0 && payload < ENV_COUNT) envFocus_ = payload;
        audio_.play(Sfx::Click, 1.0f, 0.6f);
        break;
    case ACT_BuyEnvironment:
        if (payload >= 0 && payload < ENV_COUNT && !gm_.isEnvironmentUnlocked(payload)) {
            const uint32_t before = achievementMask();
            if (gm_.buyEnvironment(payload)) {
                envFocus_ = payload;
                audio_.play(Sfx::Unlock);
                addToast("New course unlocked: " + gm_.environment(payload).name + "!", kToastGold, 3.0f);
                checkUnlocksAndAchievements();
                announceNewAchievements(before);
            } else {
                std::string reason;
                gm_.canUnlockEnvironment(payload, &reason);
                audio_.play(Sfx::Back);
                addToast(reason.empty() ? "This course cannot be unlocked yet." : reason, kToastRed, 2.4f);
            }
        }
        break;
    case ACT_SelectEnvironment:
        if (payload >= 0 && payload < ENV_COUNT && gm_.isEnvironmentUnlocked(payload)) {
            gm_.selectEnvironment(payload);
            envFocus_ = payload;
            audio_.play(Sfx::Click);
        }
        break;
    case ACT_ToggleShake:
        gm_.settings.screenShake = !gm_.settings.screenShake;
        camera_.setShakeEnabled(gm_.settings.screenShake);
        gm_.saveSettings();
        audio_.play(Sfx::Click);
        break;
    case ACT_ToggleFullscreen:
        gm_.settings.fullscreen = !gm_.settings.fullscreen;
        toggleFullscreen();
        gm_.saveSettings();
        audio_.play(Sfx::Click);
        break;
    default:
        break;
    }
}

// ===========================================================================
// Main loop
// ===========================================================================
int Game::run() {
    if (!window_.isOpen()) return 1;
    window_.setActive(true);
    sf::Clock clock;
    while (running_ && window_.isOpen()) {
        frameDt_ = clampf(clock.restart().asSeconds(), 0.0f, 0.1f);
        pumpWindowEvents();
        if (!running_) break;
        update(frameDt_);
        if (!running_) break;
        render();
        // One-shot input edges are consumed by the frame that rendered them.
        uiInput_.mousePressed = false;
        uiInput_.mouseReleased = false;
    }
    return 0;
}

// ===========================================================================
// Scripted capture / verification mode
// ===========================================================================
void Game::captureFrame(const std::string& name) {
    if (options_.captureDir.empty() || !window_.isOpen()) return;
    std::error_code ec;
    std::filesystem::create_directories(options_.captureDir, ec);
    const std::filesystem::path out = std::filesystem::path(options_.captureDir) / name;
    sf::Texture tex;
    if (!tex.create(window_.getSize().x, window_.getSize().y)) return;
    tex.update(window_);
    const sf::Image img = tex.copyToImage();
    img.saveToFile(out.string());
}

void Game::runCaptureScript() {
    if (options_.captureDir.empty() || !window_.isOpen()) return;
    std::error_code ec;
    std::filesystem::create_directories(options_.captureDir, ec);
    std::ofstream report((std::filesystem::path(options_.captureDir) / "capture_report.txt").string(), std::ios::trunc);
    auto advance = [this](int frames) { for (int i = 0; i < frames; ++i) update(1.0f / 60.0f); };
    // Render one frame; render() saves pendingCapture_ from the freshly drawn buffer.
    auto snap = [this](const char* name) { pendingCapture_ = name; render(); };
    auto step = [&advance, &snap](const char* name) { advance(1); snap(name); };

    uiInput_ = UiInput{};
    step("01_main_menu.png");
    report << "screen_after_boot=" << static_cast<int>(screen_) << "\n";

    // Wallet boost for purchase flows in this throwaway profile.
    gm_.addCoins(900);

    // ---- Garage ------------------------------------------------------------
    handleUiEvent({ACT_OpenGarage, -1});
    step("02_garage_jeep.png");
    handleUiEvent({ACT_FocusVehicle, VEH_Monster});
    step("03_garage_monster_locked.png");
    handleUiEvent({ACT_FocusVehicle, VEH_Jeep});
    handleUiEvent({ACT_StartRace, VEH_Jeep});
    advance(1);
    report << "start_from_garage=" << ((screen_ == Screen::Game && runEnv_ == gm_.selectedEnvironment()) ? 1 : 0) << "\n";
    goToMainMenu();

    // ---- Upgrades ----------------------------------------------------------
    handleUiEvent({ACT_OpenUpgrades, -1});
    step("04_upgrades.png");
    handleUiEvent({ACT_Upgrade, 0});
    step("05_upgrades_after_buy.png");
    report << "wallet_after_upgrade=" << gm_.wallet() << " engine_level=" << gm_.upgradeLevel(VEH_Jeep, UpgradeType::Engine) << "\n";

    // ---- Courses / progression graph ---------------------------------------
    goToMainMenu();
    handleUiEvent({ACT_OpenEnvironments, -1});
    handleUiEvent({ACT_FocusEnvironment, ENV_Desert});
    step("06_courses_desert_unlockable.png");
    handleUiEvent({ACT_BuyEnvironment, ENV_Desert});
    advance(1);
    report << "desert_unlocked=" << (gm_.isEnvironmentUnlocked(ENV_Desert) ? 1 : 0) << " wallet=" << gm_.wallet() << "\n";
    handleUiEvent({ACT_FocusEnvironment, ENV_Snow});
    step("07_courses_snow_locked.png");
    handleUiEvent({ACT_FocusEnvironment, ENV_Forest});
    step("08_courses_forest_unlockable.png");
    handleUiEvent({ACT_BuyEnvironment, ENV_Forest});
    advance(1);
    report << "unlocked_envs=" << gm_.unlockedEnvironmentCount() << " wallet=" << gm_.wallet() << "\n";
    handleUiEvent({ACT_FocusEnvironment, ENV_Desert});
    step("09_courses_after_unlocks.png");
    goToMainMenu();

    // ---- Records + settings -------------------------------------------------
    handleUiEvent({ACT_OpenRecords, -1});
    step("10_records_empty.png");
    goToMainMenu();
    handleUiEvent({ACT_OpenSettings, -1});
    step("11_settings.png");
    goToMainMenu();

    // ---- Real run ------------------------------------------------------------
    handleUiEvent({ACT_Play, -1});
    scriptedGas_ = true;
    advance(150);
    step("12_gameplay.png");
    report << "run_phase_at_2_5s=" << static_cast<int>(phase_) << " dist=" << distance_
           << " speed_kmh=" << vehicle_.speedKmh() << " fuel=" << vehicle_.fuelFraction() << " coins=" << runCoins_ << "\n";

    handleUiEvent({ACT_Pause, -1});
    step("13_pause.png");
    handleUiEvent({ACT_Resume, -1});
    advance(4);

    scriptedGas_ = true;
    int frames = 0, seq = 0, crashFrames = 0;
    bool crashSnapped = false, crashPostSnapped = false;
    RunPhase prevPhase = phase_;
    while (frames < 9000 && screen_ == Screen::Game && phase_ == RunPhase::Playing) {
        update(1.0f / 60.0f);
        ++frames;
        if (phase_ == RunPhase::Playing && frames % 40 == 0 && seq < 9) {
            ++seq;
            const std::string seqName = "run_" + std::string(seq < 10 ? "0" : "") + std::to_string(seq) + ".png";
            snap(seqName.c_str());
        }
        if (phase_ != prevPhase) {
            report << "phase_change frame=" << frames << " phase=" << static_cast<int>(phase_)
                   << " x=" << vehicle_.position().x << " y=" << vehicle_.position().y
                   << " angle_deg=" << vehicle_.angle() * 180.0f / PI << " airTime=" << airTime_
                   << " fuel=" << vehicle_.fuelFraction() << "\n";
            prevPhase = phase_;
        }
        if (phase_ == RunPhase::Crashed) {
            ++crashFrames;
            if (!crashSnapped) {
                snap("run_crash_moment.png");
                crashSnapped = true;
            } else if (crashFrames == 20 && !crashPostSnapped) {
                snap("run_crash_20f.png");
                crashPostSnapped = true;
            }
        }
    }
    report << "run_end_phase=" << static_cast<int>(phase_) << " distance=" << distance_
           << " coins=" << (runCoins_ + flipBonusCoins_) << " flips=" << flipsLanded_
           << " fuel=" << vehicle_.fuelFraction() << " sim_frames=" << frames << "\n";
    if (phase_ == RunPhase::Playing) handleCrash(GameEvent{});
    scriptedGas_ = false;
    frames = 0;
    while (frames < 400 && !showGameOver_) {
        update(1.0f / 60.0f);
        ++frames;
    }
    advance(34);
    snap("14_gameover.png");
    report << "gameover_shown=" << (showGameOver_ ? 1 : 0) << " completed=" << (summary_.completed ? 1 : 0)
           << " totalRewards=" << summary_.totalRewards << " distanceBonus=" << summary_.distanceBonus
           << " newBest=" << (summary_.newBest ? 1 : 0) << " wallet=" << gm_.wallet() << "\n";
    advance(20);
    snap("15_gameover_settled.png");

    handleUiEvent({ACT_MainMenu, -1});
    advance(1);
    handleUiEvent({ACT_OpenRecords, -1});
    step("16_records_after_run.png");
    report << "leaderboard_entries=" << gm_.leaderboard().size() << " totalRuns=" << gm_.totalRuns() << "\n";
    report << "achievements:";
    int ai = 0;
    const uint32_t mask = achievementMask();
    for (const AchievementDef& d : gm_.achievementDefs()) {
        report << " " << d.key << "=" << ((mask & (1u << ai)) ? 1 : 0);
        ++ai;
    }
    report << "\n";

    // =======================================================================
    // Extended verification (capture mode only):
    //   1. Autopilot completes a course with the starter Jeep.
    //   2. Every environment renders + plays under the autopilot.
    //   3. Every vehicle drives and is rendered in gameplay.
    //   4. Idling until the tank runs dry triggers the out-of-fuel game over.
    // =======================================================================
    auto settleAfterRun = [this, &advance, &snap](const char* shotName) {
        int guard = 0;
        while (guard < 300 && !showGameOver_) { advance(1); ++guard; }
        advance(24);
        if (shotName && *shotName) snap(shotName);
    };
    auto playAuto = [this, &advance, &settleAfterRun, &snap](int veh, int env, int maxFrames, int shotAtFrame,
                                                             const char* shotName, const char* finalShot) {
        goToMainMenu();
        scriptedGas_ = false;
        scriptedBrake_ = false;
        autopilot_ = true;
        startRun(veh, env);
        int frames = 0;
        bool shot = false;
        while (frames < maxFrames && phase_ == RunPhase::Playing) {
            advance(1);
            ++frames;
            if (!shot && shotAtFrame > 0 && frames >= shotAtFrame) {
                snap(shotName);
                shot = true;
            }
        }
        if (phase_ == RunPhase::Playing) handleCrash(GameEvent{});
        settleAfterRun(finalShot);
    };

    gm_.addCoins(100000); // test funds for the throwaway verification profile

    // ---- 2. Starter Jeep full autopilot run on Clover Hills -----------------
    autopilot_ = true;
    goToMainMenu();
    startRun(VEH_Jeep, ENV_Countryside);
    {
        int frames = 0, seq = 0;
        while (frames < 7200 && phase_ == RunPhase::Playing) {
            advance(1);
            ++frames;
            if (frames % 300 == 0 && seq < 3) {
                ++seq;
                const std::string n = "auto_hills_" + std::to_string(seq) + ".png";
                snap(n.c_str());
            }
        }
        if (phase_ == RunPhase::Playing) handleCrash(GameEvent{});
        settleAfterRun("auto_hills_finish.png");
        report << "auto_jeep_hills: phase=" << static_cast<int>(phase_) << " completed=" << (summary_.completed ? 1 : 0)
               << " distance=" << summary_.distance << " frames=" << frames << " coins=" << summary_.coinsCollected
               << " flips=" << summary_.flips << " flipBonus=" << summary_.flipBonuses
               << " completionBonus=" << summary_.completionBonus << " fuel=" << vehicle_.fuelFraction()
               << " rewards=" << summary_.totalRewards << "\n";
    }

    // ---- 3. Every environment (unlock via the real shop API) ----------------
    const int envOrder[] = {ENV_Countryside, ENV_Desert, ENV_Forest, ENV_Snow, ENV_Volcano, ENV_Moon};
    for (int envId : envOrder) {
        if (!gm_.isEnvironmentUnlocked(envId)) gm_.buyEnvironment(envId);
        const std::string key = gm_.environment(envId).key;
        const std::string midShot = "env_" + key + ".png";
        playAuto(VEH_Jeep, envId, 5400, 330, midShot.c_str(), nullptr);
        report << "env_" << key << ": unlocked=" << (gm_.isEnvironmentUnlocked(envId) ? 1 : 0)
               << " phase=" << static_cast<int>(phase_) << " completed=" << (summary_.completed ? 1 : 0)
               << " distance=" << summary_.distance << " coins=" << summary_.coinsCollected
               << " flips=" << summary_.flips << " rewards=" << summary_.totalRewards
               << " fuel=" << vehicle_.fuelFraction() << " best=" << gm_.bestDistance(envId) << "\n";
    }

    // ---- 4. Every vehicle in gameplay --------------------------------------
    const int vehOrder[] = {VEH_Jeep, VEH_Bike, VEH_Monster, VEH_Sports, VEH_Tractor, VEH_Tank, VEH_Truck};
    for (int vehId : vehOrder) {
        if (!gm_.isVehicleOwned(vehId)) gm_.buyVehicle(vehId);
        const std::string key = gm_.vehicle(vehId).key;
        const std::string midShot = "veh_" + key + ".png";
        playAuto(vehId, ENV_Countryside, 5400, 330, midShot.c_str(), nullptr);
        report << "veh_" << key << ": owned=" << (gm_.isVehicleOwned(vehId) ? 1 : 0)
               << " phase=" << static_cast<int>(phase_) << " completed=" << (summary_.completed ? 1 : 0)
               << " distance=" << summary_.distance << " coins=" << summary_.coinsCollected
               << " flips=" << summary_.flips << " fuel=" << vehicle_.fuelFraction()
               << " rewards=" << summary_.totalRewards << "\n";
    }

    // ---- 5. Fuel exhaustion while idling (no throttle) ----------------------
    goToMainMenu();
    autopilot_ = false;
    scriptedGas_ = false;
    scriptedBrake_ = false;
    startRun(VEH_Jeep, ENV_Countryside);
    {
        int frames = 0;
        while (frames < 14000 && phase_ == RunPhase::Playing) {
            advance(1);
            ++frames;
        }
        report << "fuel_out: phase_after=" << static_cast<int>(phase_) << " frames=" << frames
               << " fuel=" << vehicle_.fuelFraction() << " outOfFuel=" << (outOfFuel_ ? 1 : 0) << "\n";
        settleAfterRun("fuel_out_gameover.png");
        report << "fuel_out_summary: completed=" << (summary_.completed ? 1 : 0) << " distance=" << summary_.distance
               << " rewards=" << summary_.totalRewards << " shown=" << (showGameOver_ ? 1 : 0) << "\n";
    }
    autopilot_ = false;
    goToMainMenu();

    // ---- 6. Pause-menu restart regression ------------------------------------
    // Restarting directly from a paused run must destroy the old Box2D bodies
    // before the world is replaced and rebuild terrain / pickups cleanly.
    scriptedGas_ = false;
    scriptedBrake_ = false;
    startRun(VEH_Jeep, ENV_Countryside);
    scriptedGas_ = true;
    advance(90);
    scriptedGas_ = false;
    const int preRestartBodies = static_cast<int>(physics_.raw().GetBodyCount());
    handleUiEvent({ACT_Pause, -1});
    handleUiEvent({ACT_Restart, -1});
    advance(3);
    report << "restart_from_pause: screen=" << static_cast<int>(screen_) << " phase=" << static_cast<int>(phase_)
           << " paused=" << (paused_ ? 1 : 0) << " dist=" << distance_ << " fuel=" << vehicle_.fuelFraction()
           << " speed=" << vehicle_.speedKmh() << " bodies=" << physics_.raw().GetBodyCount()
           << " preRestartBodies=" << preRestartBodies << "\n";
    snap("restart_after_pause.png");
    goToMainMenu();

    // Persistence: reload the throwaway profile through a fresh GameManager.
    gm_.save();
    GameManager reloaded = GameManager(options_.profileDir.empty() ? exeDir_.string() : options_.profileDir);
    report << "reload_wallet=" << reloaded.wallet() << " reload_runs=" << reloaded.totalRuns()
           << " reload_envs=" << reloaded.unlockedEnvironmentCount() << " reload_lb=" << reloaded.leaderboard().size()
           << " reload_engine_lv=" << reloaded.upgradeLevel(VEH_Jeep, UpgradeType::Engine) << "\n";
    report.flush();
    running_ = false;
}

} // namespace hca
