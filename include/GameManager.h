#pragma once

// Hill Climb Adventure - persistent profile, vehicle/environment registry,
// upgrade economy, achievements and leaderboard.
#include "Common.h"
#include "DSA.h"

#include <string>

namespace hca {

struct VehicleConfig {
    int id = 0;
    std::string key, name, tagline, skill;
    sf::Color primary{255, 186, 46}, secondary{57, 68, 86}, accent{255, 108, 58};
    sf::Color wheelColor{38, 36, 44}, rimColor{212, 218, 228}, driverShirt{235, 78, 62};
    float mass = 300.0f;           // kg
    float bodyHalfW = 1.2f, bodyHalfH = 0.3f, bodyYOffset = 0.1f;
    float wheelX[2] = {-0.9f, 0.9f};   // rear, front - chassis local metres
    float wheelY[2] = {-0.3f, -0.3f};
    float wheelRadius[2] = {0.43f, 0.43f};
    float suspensionStiffness = 15000.0f, suspensionDamping = 1300.0f, suspensionTravel = 0.22f;
    float engineTorque = 560.0f;   // N*m per driven wheel
    float maxSpeed = 24.0f;        // m/s (no-load wheel speed)
    float grip = 1.2f;
    float fuelCapacity = 100.0f, fuelBurn = 1.55f;
    float headX = 0.25f, headY = 1.0f, headRadius = 0.2f; // crash sensor
    float driverX = -0.15f, driverY = 0.35f;             // drawn torso origin
    float previewScale = 1.0f;
    int price = 0, upgradeBaseCost = 150;
    float topSpeedKmh() const { return maxSpeed * 3.6f; }
};

struct EnvironmentConfig {
    int id = 0;
    std::string key, name, tagline, description;
    float length = 1000.0f, gravity = -9.8f;
    float hillAmp = 3.0f, hillFreq = 1.0f, roughness = 0.35f, fuelSpacing = 140.0f;
    int unlockCost = 0;
    uint32_t seed = 1234;
    // Visual palette (also drives background, terrain and particle colours).
    sf::Color skyTop{70, 150, 225}, skyMid{125, 190, 240}, skyBottom{210, 238, 250};
    sf::Color sun{255, 232, 150}, cloud{255, 255, 255};
    sf::Color mountainFar{122, 164, 196}, mountainMid{95, 150, 152}, mountainNear{91, 164, 95};
    sf::Color groundTop{95, 185, 74}, groundMid{76, 146, 67}, groundDeep{71, 50, 44}, groundLine{150, 224, 96};
    sf::Color accent{252, 214, 79}, dust{205, 187, 140}, fog{210, 235, 245}, uiAccent{255, 196, 58};
    float ambient = 0.0f;
    // Feature flags used by the procedural background and decoration generator.
    bool stars = false, snowfall = false, leaves = false, embers = false;
    bool planet = false, mesas = false, lava = false, aurora = false;
};

struct Settings {
    float musicVolume = 55.0f; // 0..100
    float sfxVolume = 75.0f;
    bool screenShake = true;
    bool fullscreen = false;
};

struct UpgradeLevels {
    int engine = 0, suspension = 0, fuel = 0;
};

struct LeaderboardEntry {
    float distance = 0.0f;
    int coins = 0;
    int environment = 0;
    int vehicle = 0;
    bool completed = false;
    double timestamp = 0.0;
};

struct AchievementDef { std::string key, name, description; };
struct AchievementView { std::string name, description; bool unlocked = false; };

struct RunSummary {
    float distance = 0.0f;
    int coinsCollected = 0;
    int flipBonuses = 0;
    int flips = 0;
    int distanceBonus = 0;
    int completionBonus = 0;
    int totalRewards = 0;
    bool completed = false;
    bool newBest = false;
    int environment = 0;
    int vehicle = 0;
};

class GameManager {
public:
    explicit GameManager(std::string dataDirectory = ".");

    const VehicleConfig& vehicle(int id) const;
    const EnvironmentConfig& environment(int id) const;
    const dsa::DynamicArray<int>& vehicleOrder() const { return vehicleOrder_; }
    const dsa::DynamicArray<int>& environmentOrder() const { return environmentOrder_; }
    UpgradeLevels upgradesFor(int vehicleId) const;
    int upgradeLevel(int vehicleId, UpgradeType type) const;
    int upgradeCost(int vehicleId, UpgradeType type) const;
    int maxUpgradeLevel() const { return 5; }

    bool isVehicleOwned(int id) const;
    bool buyVehicle(int id);
    bool isEnvironmentUnlocked(int id) const;
    bool canUnlockEnvironment(int id, std::string* reason = nullptr) const;
    bool buyEnvironment(int id);
    bool buyUpgrade(int vehicleId, UpgradeType type);
    dsa::DynamicArray<int> routeToEnvironment(int id) const;

    int wallet() const { return coins_; }
    void addCoins(int amount) { if (amount > 0) coins_ += amount; }
    int selectedVehicle() const { return selectedVehicle_; }
    int selectedEnvironment() const { return selectedEnvironment_; }
    void selectVehicle(int id);
    void selectEnvironment(int id);

    RunSummary finalizeRun(float distance, int coinsCollected, int flipBonusCoins, int flips, bool completed);
    bool unlockAchievement(const std::string& key);
    bool hasAchievement(const std::string& key) const;
    dsa::DynamicArray<AchievementView> achievementsSorted() const;

    int bestDistance(int envId) const;
    int stat(const std::string& key) const;
    int totalRuns() const { return stat("totalRuns"); }
    int totalCoinsEarned() const { return stat("totalCoinsEarned"); }
    int unlockedEnvironmentCount() const;
    int ownedVehicleCount() const;
    const dsa::DynamicArray<LeaderboardEntry>& leaderboard() const { return leaderboard_; }
    const dsa::DynamicArray<AchievementDef>& achievementDefs() const { return achievementDefs_; }
    const dsa::Graph& progressionGraph() const { return progressionGraph_; }

    void load();
    void save() const;
    void saveSettings() const;

    Settings settings;

private:
    void buildVehicles();
    void buildEnvironments();
    void buildProgressionGraph();
    void buildAchievements();
    int& statRef(const std::string& key);
    std::string savePath() const;

    dsa::HashMap<int, VehicleConfig> vehicles_;
    dsa::HashMap<int, EnvironmentConfig> environments_;
    dsa::DynamicArray<int> vehicleOrder_;
    dsa::DynamicArray<int> environmentOrder_;
    dsa::HashMap<int, bool> ownedVehicles_;
    dsa::HashMap<int, bool> unlockedEnvironments_;
    dsa::HashMap<int, int> upgradeLevels_; // key = vehicleId * 4 + upgrade type
    dsa::HashMap<std::string, int> stats_;  // player stats + achievement flags
    dsa::DynamicArray<LeaderboardEntry> leaderboard_;
    dsa::DynamicArray<AchievementDef> achievementDefs_;
    dsa::Graph progressionGraph_;

    int coins_ = 0;
    int selectedVehicle_ = VEH_Jeep;
    int selectedEnvironment_ = ENV_Countryside;
    std::string dataDirectory_;
};

} // namespace hca
