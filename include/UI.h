#pragma once

// Immediate-mode vector UI: menus, garage, upgrade shop, environment graph
// map, records/achievements, settings, in-game HUD, pause and game-over panels.
#include "AudioManager.h"
#include "Common.h"
#include "DSA.h"
#include "GameManager.h"
#include "GraphicsUtil.h"

#include <string>

namespace hca {

struct UiInput {
    Vec2 mouse;
    bool mouseDown = false;
    bool mousePressed = false;
    bool mouseReleased = false;
};

// Widget action identifiers emitted through UiEvent.
enum UiAction : int {
    ACT_None = 0,
    ACT_Play, ACT_OpenGarage, ACT_OpenUpgrades, ACT_OpenEnvironments, ACT_OpenRecords, ACT_OpenSettings,
    ACT_Back, ACT_Exit, ACT_StartRace, ACT_Resume, ACT_Restart, ACT_MainMenu, ACT_Pause,
    ACT_SelectVehicle, ACT_FocusVehicle, ACT_BuyVehicle, ACT_PrevVehicle, ACT_NextVehicle,
    ACT_Upgrade, ACT_SelectEnvironment, ACT_FocusEnvironment, ACT_BuyEnvironment,
    ACT_ToggleShake, ACT_ToggleFullscreen
};

struct UiEvent {
    int action = ACT_None;
    int payload = -1;
};

// Snapshot of live gameplay state for the HUD.
struct HudModel {
    const EnvironmentConfig* env = nullptr;
    const VehicleConfig* vehicle = nullptr;
    float distance = 0.0f;
    float finish = 1000.0f;
    int coins = 0;
    float fuel01 = 1.0f;
    float speedKmh = 0.0f;
    int flips = 0;
    bool lowFuel = false;
    bool outOfFuel = false;
    bool paused = false;
    bool playing = true;
    bool accelerating = false;
    bool braking = false;
    float airTime = 0.0f;
};

struct ToastView {
    std::string text;
    sf::Color color;
    float alpha = 1.0f;
};

enum UiIcon : int {
    ICON_None = -1, ICON_Play = 0, ICON_Garage, ICON_Globe, ICON_Boost, ICON_Trophy, ICON_Gear, ICON_Exit,
    ICON_Pause, ICON_Back, ICON_Coin, ICON_Lock, ICON_Star, ICON_Check, ICON_Flag, ICON_ArrowLeft,
    ICON_ArrowRight, ICON_Fuel
};

class UI {
public:
    explicit UI(const sf::Font& font);

    void beginFrame(sf::RenderTarget& rt, const UiInput& input, float dt);
    void endFrame() {}
    UiEvent event() const { return event_; }
    float elapsed() const { return time_; }

    // ---- Screen renderers (emit actions through event()) ----
    void drawMainMenu(const GameManager& gm, float time, float pulse);
    void drawVehicleSelect(const GameManager& gm, float time, int focusVehicle, float wheelSpin);
    void drawUpgrades(const GameManager& gm, float time, int vehicleId, float wheelSpin);
    void drawEnvironmentSelect(const GameManager& gm, float time, float pulse, int focusEnv);
    void drawLeaderboard(const GameManager& gm, float time);
    bool drawSettings(Settings& settings, float time); // returns true if a slider changed
    void drawHud(const HudModel& hud, const dsa::LinkedList<ToastView>& toasts, float time);
    void drawPause(float time);
    void drawGameOver(const RunSummary& summary, const EnvironmentConfig& env, const VehicleConfig& vehicle, float appear, float time);

    // On-screen pedal regions registered by drawHud (valid until next drawHud).
    bool gasPedalHeld() const { return input_.mouseDown && gasRect_.contains(input_.mouse.x, input_.mouse.y); }
    bool brakePedalHeld() const { return input_.mouseDown && brakeRect_.contains(input_.mouse.x, input_.mouse.y); }
    bool mouseOverUiButton() const { return overButton_; }

    // Shared decorative helpers (also used by Game for non-UI overlays).
    void drawPanel(const Rectf& r, float radius = 22.0f, sf::Color fill = sf::Color(34, 38, 60, 246),
                   sf::Color outline = sf::Color(255, 255, 255, 28), float outlineThickness = 2.0f) const;
    void drawCoin(float cx, float cy, float r) const;
    void drawIcon(int icon, float cx, float cy, float r, sf::Color color) const;

private:
    // ---- Widget primitives ----
    bool hovered(const Rectf& r) const;
    bool button(const Rectf& r, const std::string& label, int action, int payload = -1, int style = 1,
                bool enabled = true, int icon = ICON_None);
    bool iconButton(const Rectf& r, int icon, int action, int payload = -1, int style = 1, bool enabled = true);
    bool slider(int id, const Rectf& r, float& value01, sf::Color fill);
    void drawToggle(const Rectf& r, bool on, int action, int payload = -1, const std::string& label = "",
                    const std::string& desc = "");
    void textMid(float x, float cy, const std::string& text, unsigned size, sf::Color color,
                 TextAlign align = TextAlign::Center, float outline = 0.0f,
                 sf::Color outlineColor = sf::Color::Transparent, bool shadow = false) const;
    void drawTopBar(const std::string& title, const std::string& subtitle, int wallet, bool showBack, float time);
    void drawWalletPill(const Rectf& r, int wallet) const;
    void drawChip(float x, float cy, const std::string& text, unsigned size, sf::Color fill, sf::Color textColor,
                  float padX = 16.0f, float height = 30.0f) const;
    void drawStarFan(float cx, float cy, float r, sf::Color color, float rotation = -PI * 0.5f) const;
    void drawCheckMark(float cx, float cy, float r, sf::Color color, float thickness) const;

    // ---- Screen-art helpers ----
    void drawStage(const sf::FloatRect& stage, const EnvironmentConfig& env, float time, float radius = 22.0f) const;
    void drawVehicleOnStage(const sf::FloatRect& stage, const EnvironmentConfig& env, const VehicleConfig& cfg,
                            float pixelsPerMetre, float wheelSpin, float time, float groundOffset = 34.0f) const;
    void drawMiniLandscape(const sf::FloatRect& r, const EnvironmentConfig& env, float time) const;
    void drawStatBar(float x, float y, float w, const std::string& label, float value01, const std::string& valueText,
                     sf::Color fill) const;
    void drawIconBox(float cx, float cy, float size, int icon, sf::Color fill, sf::Color iconColor) const;

    const sf::Font& font_;
    sf::RenderTarget* rt_ = nullptr;
    UiInput input_;
    float dt_ = 0.016f;
    float time_ = 0.0f;
    UiEvent event_;
    int activeSlider_ = 0;
    bool overButton_ = false;
    Rectf gasRect_, brakeRect_;
};

} // namespace hca
