#pragma once

// Top-level game controller: window/view management, screen navigation stack,
// fixed-timestep gameplay loop, collectibles (spatial hash), timed events
// (priority queue), HUD feed (linked list), audio and persistence.
#include "AudioManager.h"
#include "Background.h"
#include "Camera.h"
#include "Common.h"
#include "DSA.h"
#include "Effects.h"
#include "GameManager.h"
#include "Physics.h"
#include "Terrain.h"
#include "UI.h"
#include "Vehicle.h"
#include "VehicleArt.h"

#include <SFML/Graphics.hpp>

#include <filesystem>
#include <string>

namespace hca {

struct GameOptions {
    bool enableAudio = true;
    bool enableVsync = true;
    std::string captureDir; // when set, scripted screenshots are captured and the game exits
    std::string profileDir; // when set, overrides the profile directory (used by automated checks)
};

class Game {
public:
    Game(const std::filesystem::path& exeDir, GameOptions options = {});
    ~Game();

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    int run();

private:
    // ---- Helper types -------------------------------------------------------
    struct Collectible {
        enum Type { Coin = 0, Fuel = 1 };
        Type type = Coin;
        float x = 0.0f, y = 0.0f;
        int value = 10;
        bool active = true;
        float phase = 0.0f;
    };

    struct ScheduledEvent {
        enum Kind { ShowGameOver = 0, LowFuelTick = 1, Tip = 2 };
        float due = 0.0f;
        Kind kind = ShowGameOver;
        int value = 0;
    };
    struct ScheduledCompare {
        // PriorityQueue treats comp(a,b) == true as "a has lower priority".
        // Earlier due time must win, so a later event compares "lower".
        bool operator()(const ScheduledEvent& a, const ScheduledEvent& b) const {
            if (a.due != b.due) return a.due > b.due;
            return static_cast<int>(a.kind) > static_cast<int>(b.kind);
        }
    };

    struct Toast {
        std::string text;
        sf::Color color;
        float life = 0.0f;
        float maxLife = 1.0f;
    };

    // ---- Window / startup ---------------------------------------------------
    void configureWindow();
    void updateUiView();
    void pumpWindowEvents();
    void handleKeyPress(const sf::Event::KeyEvent& key);
    Vec2 currentMouse() const;

    // ---- Frame pipeline -----------------------------------------------------
    void update(float dt);
    void render();
    void renderWorld();
    void drawCollectibles();
    void handleUiEvent(const UiEvent& ev);

    // ---- Navigation ---------------------------------------------------------
    void openSubScreen(Screen sub);
    void goBack();
    void goToMainMenu();
    void toggleFullscreen();

    // ---- Run lifecycle ------------------------------------------------------
    void startRun(int vehicleId, int envId);
    void restartRun();
    void setupPhysicsAndTerrain();
    void generateCollectibles();
    HudModel buildHudModel() const;
    void finalizeRun();

    // ---- Fixed-step simulation ---------------------------------------------
    void stepGameplay(float dt);
    void collectPickups();
    void processGameEvents();
    void updateAirAndFlips(float dt);
    void handleLanding();
    void handleCrash(const GameEvent& ev);
    void handleOutOfFuelGameOver();
    void handleFinish();
    void emitDriveEffects(float dt);
    void checkUnlocksAndAchievements();

    // ---- Timed event scheduler ---------------------------------------------
    void schedule(float delay, ScheduledEvent::Kind kind, int value = 0);
    void tickScheduler(float dt);

    // ---- Achievements ------------------------------------------------------
    uint32_t achievementMask() const;
    void announceNewAchievements(uint32_t beforeMask);

    // ---- Feedback -----------------------------------------------------------
    void addToast(const std::string& text, sf::Color color, float life = 2.4f);
    void updateToasts(float dt);
    void refreshToastViews();
    void syncEngineAudio();

    // ---- Scripted capture mode ---------------------------------------------
    void runCaptureScript();
    void captureFrame(const std::string& name);

    // ---- Data ---------------------------------------------------------------
    std::filesystem::path exeDir_, assetDir_;
    GameOptions options_;

    sf::RenderWindow window_;
    sf::View uiView_;
    sf::FloatRect viewportPixels_;
    sf::Font font_;
    bool fontLoaded_ = false;
    bool running_ = true;

    // Declared before GameManager is not required, but GameManager must exist
    // before UI uses it; UI only stores a font reference, so construct after font_.
    GameManager gm_;
    AudioManager audio_;
    UI ui_;

    Background background_;
    Terrain terrain_;
    Camera camera_;
    dsa::Queue<GameEvent> gameEvents_;
    PhysicsWorld physics_;
    Vehicle vehicle_;
    FixtureTag groundTag_{FixtureTag::Ground, 0};
    b2Body* groundBody_ = nullptr;
    Effects effects_;
    dsa::DynamicArray<Collectible> collectibles_;
    dsa::SpatialHashGrid pickupGrid_{8.0f};
    dsa::PriorityQueue<ScheduledEvent, ScheduledCompare> scheduler_;
    dsa::LinkedList<Toast> toasts_;
    dsa::LinkedList<ToastView> toastViews_;
    dsa::Stack<Screen> nav_;
    dsa::Stack<std::string> stuntHistory_;

    // ---- Screen state -------------------------------------------------------
    Screen screen_ = Screen::MainMenu;
    int garageFocus_ = VEH_Jeep;
    int upgradeFocus_ = VEH_Jeep;
    int envFocus_ = ENV_Countryside;
    bool settingsDirty_ = false;

    // ---- Input state --------------------------------------------------------
    UiInput uiInput_;
    bool gasKey_ = false, brakeKey_ = false;
    bool gasPedal_ = false, brakePedal_ = false;
    VehicleInput lastInput_{};

    // ---- Time ---------------------------------------------------------------
    float time_ = 0.0f;
    float worldTime_ = 0.0f;
    float wheelSpin_ = 0.0f;
    float frameDt_ = 1.0f / 60.0f;
    float accumulator_ = 0.0f;
    float scheduledClock_ = 0.0f;

    // ---- Run state ----------------------------------------------------------
    int runVehicle_ = VEH_Jeep;
    int runEnv_ = ENV_Countryside;
    uint32_t layoutSeed_ = 1;
    uint32_t runSerial_ = 0;
    RunPhase phase_ = RunPhase::Over;
    bool paused_ = false;
    bool runFinalized_ = false;
    float runTime_ = 0.0f;
    float distance_ = 0.0f;
    int runCoins_ = 0;
    int flipBonusCoins_ = 0;
    int flipsLanded_ = 0;
    int flipsThisAir_ = 0;
    int pendingFlipsInAir_ = 0;
    float pendingFlipBonus_ = 0.0f;
    float airTime_ = 0.0f;
    float airRotation_ = 0.0f;
    float fallSpeed_ = 0.0f;
    float prevAngle_ = 0.0f;
    bool wasGrounded_ = true;
    bool outOfFuel_ = false;
    bool lowFuelWarned_ = false;
    float outOfFuelStuckTime_ = 0.0f;
    float gameOverAppear_ = 0.0f;
    bool showGameOver_ = false;
    float dustAccum_ = 0.0f;
    float smokeAccum_ = 0.0f;
    bool scriptedGas_ = false;
    bool scriptedBrake_ = false;
    bool autopilot_ = false;
    int coinPopupBatch_ = 0;
    float coinPopupTimer_ = 0.0f;
    Vec2 coinPopupPos_{};
    std::string pendingCapture_;
    RunSummary summary_{};

    Rng miscRng_{0x51A7E123u};
};

} // namespace hca
