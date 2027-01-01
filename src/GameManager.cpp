#include "GameManager.h"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace hca {

GameManager::GameManager(std::string dataDirectory) : dataDirectory_(std::move(dataDirectory)) {
    buildVehicles();
    buildEnvironments();
    buildProgressionGraph();
    buildAchievements();

    // Defaults (a fresh profile owns the Jeep and Countryside).
    coins_ = 0;
    selectedVehicle_ = VEH_Jeep;
    selectedEnvironment_ = ENV_Countryside;
    for (int id : vehicleOrder_) {
        ownedVehicles_[id] = (id == VEH_Jeep);
        for (int t = 0; t < 3; ++t) upgradeLevels_[id * 4 + t] = 0;
    }
    for (int id : environmentOrder_) unlockedEnvironments_[id] = (id == ENV_Countryside);
    load();

    // Repair invariants even if the save file was edited or from an older build.
    if (!ownedVehicles_.getOr(VEH_Jeep, false)) ownedVehicles_[VEH_Jeep] = true;
    if (!unlockedEnvironments_.getOr(ENV_Countryside, false)) unlockedEnvironments_[ENV_Countryside] = true;
    if (!ownedVehicles_.getOr(selectedVehicle_, false)) selectedVehicle_ = VEH_Jeep;
    if (!unlockedEnvironments_.getOr(selectedEnvironment_, false)) selectedEnvironment_ = ENV_Countryside;
    for (int id : vehicleOrder_)
        for (int t = 0; t < 3; ++t) upgradeLevels_[id * 4 + t] = std::max(0, std::min(5, upgradeLevels_.getOr(id * 4 + t, 0)));
    settings.musicVolume = clampf(settings.musicVolume, 0.0f, 100.0f);
    settings.sfxVolume = clampf(settings.sfxVolume, 0.0f, 100.0f);
}

void GameManager::buildVehicles() {
    vehicleOrder_.clear();
    auto add = [this](const VehicleConfig& c) { vehicles_[c.id] = c; vehicleOrder_.push_back(c.id); };

    VehicleConfig jeep;
    jeep.id = VEH_Jeep; jeep.key = "jeep"; jeep.name = "Trail Jeep"; jeep.tagline = "The all-terrain legend.";
    jeep.skill = "Balanced handling"; jeep.primary = sf::Color(255, 188, 48); jeep.secondary = sf::Color(52, 64, 86);
    jeep.accent = sf::Color(255, 106, 54); jeep.driverShirt = sf::Color(232, 72, 62);
    jeep.mass = 340; jeep.bodyHalfW = 1.22f; jeep.bodyHalfH = 0.27f; jeep.bodyYOffset = 0.12f;
    jeep.wheelX[0] = -0.90f; jeep.wheelX[1] = 0.92f; jeep.wheelY[0] = jeep.wheelY[1] = -0.28f;
    jeep.wheelRadius[0] = jeep.wheelRadius[1] = 0.42f;
    jeep.suspensionStiffness = 14500; jeep.suspensionDamping = 1250; jeep.suspensionTravel = 0.23f;
    jeep.engineTorque = 560; jeep.maxSpeed = 24.5f; jeep.grip = 1.20f; jeep.fuelCapacity = 100; jeep.fuelBurn = 1.50f;
    jeep.headX = 0.24f; jeep.headY = 1.02f; jeep.headRadius = 0.19f; jeep.driverX = -0.22f; jeep.driverY = 0.38f;
    jeep.price = 0; jeep.upgradeBaseCost = 120; jeep.previewScale = 1.0f;
    add(jeep);

    VehicleConfig bike;
    bike.id = VEH_Bike; bike.key = "bike"; bike.name = "Dust Rider"; bike.tagline = "Light, wild and wheelie happy.";
    bike.skill = "Best acceleration & flips"; bike.primary = sf::Color(255, 92, 54); bike.secondary = sf::Color(42, 44, 58);
    bike.accent = sf::Color(255, 236, 196); bike.driverShirt = sf::Color(60, 196, 224);
    bike.mass = 175; bike.bodyHalfW = 0.58f; bike.bodyHalfH = 0.22f; bike.bodyYOffset = 0.05f;
    bike.wheelX[0] = -0.74f; bike.wheelX[1] = 0.76f; bike.wheelY[0] = bike.wheelY[1] = -0.12f;
    bike.wheelRadius[0] = bike.wheelRadius[1] = 0.36f;
    bike.suspensionStiffness = 9000; bike.suspensionDamping = 660; bike.suspensionTravel = 0.28f;
    bike.engineTorque = 390; bike.maxSpeed = 28.0f; bike.grip = 1.25f; bike.fuelCapacity = 80; bike.fuelBurn = 1.20f;
    bike.headX = 0.0f; bike.headY = 1.18f; bike.headRadius = 0.20f; bike.driverX = -0.05f; bike.driverY = 0.35f;
    bike.price = 650; bike.upgradeBaseCost = 140; bike.previewScale = 1.05f;
    add(bike);

    VehicleConfig monster;
    monster.id = VEH_Monster; monster.key = "monster"; monster.name = "Monster Mutt"; monster.tagline = "Rides over anything in its way.";
    monster.skill = "Huge wheels, plush suspension"; monster.primary = sf::Color(136, 92, 255); monster.secondary = sf::Color(52, 46, 72);
    monster.accent = sf::Color(184, 255, 94); monster.driverShirt = sf::Color(255, 184, 56);
    monster.mass = 760; monster.bodyHalfW = 1.18f; monster.bodyHalfH = 0.32f; monster.bodyYOffset = 0.55f;
    monster.wheelX[0] = -1.08f; monster.wheelX[1] = 1.10f; monster.wheelY[0] = monster.wheelY[1] = -0.26f;
    monster.wheelRadius[0] = 0.68f; monster.wheelRadius[1] = 0.66f;
    monster.suspensionStiffness = 30000; monster.suspensionDamping = 2700; monster.suspensionTravel = 0.34f;
    monster.engineTorque = 1750; monster.maxSpeed = 21.5f; monster.grip = 1.32f; monster.fuelCapacity = 105; monster.fuelBurn = 1.75f;
    monster.headX = 0.24f; monster.headY = 1.38f; monster.headRadius = 0.20f; monster.driverX = -0.10f; monster.driverY = 0.82f;
    monster.price = 1600; monster.upgradeBaseCost = 220; monster.previewScale = 0.92f;
    add(monster);

    VehicleConfig sports;
    sports.id = VEH_Sports; sports.key = "sports"; sports.name = "Vortex GT"; sports.tagline = "Low, loud and lightning fast.";
    sports.skill = "Top speed on smooth hills"; sports.primary = sf::Color(230, 48, 66); sports.secondary = sf::Color(36, 38, 48);
    sports.accent = sf::Color(250, 240, 225); sports.driverShirt = sf::Color(84, 190, 255);
    sports.mass = 315; sports.bodyHalfW = 1.42f; sports.bodyHalfH = 0.24f; sports.bodyYOffset = -0.02f;
    sports.wheelX[0] = -1.02f; sports.wheelX[1] = 1.04f; sports.wheelY[0] = sports.wheelY[1] = -0.25f;
    sports.wheelRadius[0] = sports.wheelRadius[1] = 0.36f;
    sports.suspensionStiffness = 19000; sports.suspensionDamping = 1750; sports.suspensionTravel = 0.15f;
    sports.engineTorque = 670; sports.maxSpeed = 34.0f; sports.grip = 1.35f; sports.fuelCapacity = 85; sports.fuelBurn = 1.75f;
    sports.headX = -0.08f; sports.headY = 0.66f; sports.headRadius = 0.18f; sports.driverX = -0.22f; sports.driverY = 0.30f;
    sports.price = 2200; sports.upgradeBaseCost = 260; sports.previewScale = 0.96f;
    add(sports);

    VehicleConfig tractor;
    tractor.id = VEH_Tractor; tractor.key = "tractor"; tractor.name = "Old Faithful"; tractor.tagline = "Slow and steady wins the climb.";
    tractor.skill = "Monster torque, great grip"; tractor.primary = sf::Color(62, 164, 78); tractor.secondary = sf::Color(245, 190, 50);
    tractor.accent = sf::Color(250, 240, 214); tractor.driverShirt = sf::Color(220, 102, 54);
    tractor.mass = 580; tractor.bodyHalfW = 1.12f; tractor.bodyHalfH = 0.33f; tractor.bodyYOffset = 0.36f;
    tractor.wheelX[0] = -0.72f; tractor.wheelX[1] = 0.92f; tractor.wheelY[0] = -0.08f; tractor.wheelY[1] = -0.26f;
    tractor.wheelRadius[0] = 0.62f; tractor.wheelRadius[1] = 0.40f;
    tractor.suspensionStiffness = 16000; tractor.suspensionDamping = 1650; tractor.suspensionTravel = 0.20f;
    tractor.engineTorque = 900; tractor.maxSpeed = 18.5f; tractor.grip = 1.38f; tractor.fuelCapacity = 110; tractor.fuelBurn = 1.40f;
    tractor.headX = 0.18f; tractor.headY = 1.28f; tractor.headRadius = 0.20f; tractor.driverX = -0.15f; tractor.driverY = 0.85f;
    tractor.price = 1300; tractor.upgradeBaseCost = 170; tractor.previewScale = 1.0f;
    add(tractor);

    VehicleConfig tank;
    tank.id = VEH_Tank; tank.key = "tank"; tank.name = "Iron Tortoise"; tank.tagline = "Unstoppable armour, unbothered by bumps.";
    tank.skill = "Heavyweight stability"; tank.primary = sf::Color(98, 120, 74); tank.secondary = sf::Color(52, 66, 44);
    tank.accent = sf::Color(214, 192, 120); tank.driverShirt = sf::Color(92, 168, 92);
    tank.mass = 1450; tank.bodyHalfW = 1.72f; tank.bodyHalfH = 0.36f; tank.bodyYOffset = 0.12f;
    tank.wheelX[0] = -1.12f; tank.wheelX[1] = 1.12f; tank.wheelY[0] = tank.wheelY[1] = -0.28f;
    tank.wheelRadius[0] = tank.wheelRadius[1] = 0.48f;
    tank.suspensionStiffness = 32000; tank.suspensionDamping = 4200; tank.suspensionTravel = 0.12f;
    tank.engineTorque = 2500; tank.maxSpeed = 15.5f; tank.grip = 1.55f; tank.fuelCapacity = 130; tank.fuelBurn = 1.35f;
    tank.headX = 0.0f; tank.headY = 1.12f; tank.headRadius = 0.22f; tank.driverX = -0.22f; tank.driverY = 0.58f;
    tank.price = 3200; tank.upgradeBaseCost = 320; tank.previewScale = 0.88f;
    add(tank);

    VehicleConfig truck;
    truck.id = VEH_Truck; truck.key = "truck"; truck.name = "Thunder Hauler"; truck.tagline = "A stadium truck built to fly.";
    truck.skill = "Fast, long jumps, sure-footed"; truck.primary = sf::Color(40, 142, 224); truck.secondary = sf::Color(30, 38, 58);
    truck.accent = sf::Color(255, 146, 48); truck.driverShirt = sf::Color(255, 206, 64);
    truck.mass = 540; truck.bodyHalfW = 1.50f; truck.bodyHalfH = 0.31f; truck.bodyYOffset = 0.20f;
    truck.wheelX[0] = -1.05f; truck.wheelX[1] = 1.06f; truck.wheelY[0] = truck.wheelY[1] = -0.30f;
    truck.wheelRadius[0] = truck.wheelRadius[1] = 0.48f;
    truck.suspensionStiffness = 19000; truck.suspensionDamping = 1900; truck.suspensionTravel = 0.26f;
    truck.engineTorque = 1250; truck.maxSpeed = 30.0f; truck.grip = 1.32f; truck.fuelCapacity = 100; truck.fuelBurn = 1.90f;
    truck.headX = 0.10f; truck.headY = 1.15f; truck.headRadius = 0.20f; truck.driverX = -0.10f; truck.driverY = 0.55f;
    truck.price = 4200; truck.upgradeBaseCost = 300; truck.previewScale = 0.93f;
    add(truck);
}

void GameManager::buildEnvironments() {
    environmentOrder_.clear();
    auto add = [this](const EnvironmentConfig& c) { environments_[c.id] = c; environmentOrder_.push_back(c.id); };

    EnvironmentConfig c;
    c.id = ENV_Countryside; c.key = "countryside"; c.name = "Clover Hills"; c.tagline = "Sunny green rolling countryside";
    c.description = "Gentle hills, fresh grass and a warm breeze. The perfect place to start your climb.";
    c.length = 1100; c.gravity = -9.8f; c.hillAmp = 3.1f; c.hillFreq = 1.0f; c.roughness = 0.35f; c.fuelSpacing = 135; c.unlockCost = 0; c.seed = 1337;
    c.skyTop = {62, 146, 226}; c.skyMid = {122, 196, 244}; c.skyBottom = {216, 242, 252};
    c.sun = {255, 238, 168}; c.cloud = {255, 255, 255};
    c.mountainFar = {128, 168, 200}; c.mountainMid = {104, 169, 152}; c.mountainNear = {88, 164, 94};
    c.groundTop = {99, 190, 76}; c.groundMid = {76, 148, 66}; c.groundDeep = {73, 52, 45}; c.groundLine = {166, 232, 104};
    c.accent = {254, 214, 78}; c.dust = {208, 188, 138}; c.fog = {212, 238, 247}; c.uiAccent = {255, 194, 58};
    add(c);

    c = EnvironmentConfig{};
    c.id = ENV_Desert; c.key = "desert"; c.name = "Sunscar Dunes"; c.tagline = "Golden dunes and towering mesas";
    c.description = "Big sweeping dunes under a blazing desert sun. Watch out for steep drops and loose sand.";
    c.length = 1300; c.gravity = -9.8f; c.hillAmp = 3.8f; c.hillFreq = 0.86f; c.roughness = 0.55f; c.fuelSpacing = 140; c.unlockCost = 250; c.seed = 2025;
    c.skyTop = {70, 126, 190}; c.skyMid = {246, 176, 104}; c.skyBottom = {255, 228, 170};
    c.sun = {255, 246, 196}; c.cloud = {255, 222, 182};
    c.mountainFar = {205, 136, 96}; c.mountainMid = {218, 148, 94}; c.mountainNear = {232, 172, 106};
    c.groundTop = {240, 196, 114}; c.groundMid = {207, 149, 79}; c.groundDeep = {124, 79, 54}; c.groundLine = {255, 226, 156};
    c.accent = {86, 178, 122}; c.dust = {242, 210, 154}; c.fog = {250, 224, 184}; c.uiAccent = {255, 170, 70};
    c.mesas = true;
    add(c);

    c = EnvironmentConfig{};
    c.id = ENV_Forest; c.key = "forest"; c.name = "Whisperwoods"; c.tagline = "Misty forest with winding trails";
    c.description = "Deep emerald woods where sunlight filters through towering pines and the hills never stop rolling.";
    c.length = 1250; c.gravity = -9.8f; c.hillAmp = 3.3f; c.hillFreq = 1.08f; c.roughness = 0.45f; c.fuelSpacing = 145; c.unlockCost = 350; c.seed = 3033;
    c.skyTop = {24, 78, 96}; c.skyMid = {64, 138, 124}; c.skyBottom = {160, 206, 160};
    c.sun = {255, 246, 200}; c.cloud = {226, 246, 224};
    c.mountainFar = {62, 112, 114}; c.mountainMid = {48, 100, 88}; c.mountainNear = {36, 92, 69};
    c.groundTop = {68, 142, 66}; c.groundMid = {54, 106, 55}; c.groundDeep = {50, 39, 34}; c.groundLine = {144, 200, 98};
    c.accent = {255, 196, 86}; c.dust = {168, 158, 114}; c.fog = {182, 218, 185}; c.uiAccent = {129, 214, 136};
    c.leaves = true;
    add(c);

    c = EnvironmentConfig{};
    c.id = ENV_Snow; c.key = "snow"; c.name = "Frostpeak Pass"; c.tagline = "Ice-cold winds and snowy summits";
    c.description = "A crisp alpine climb across glittering snowfields. The slopes are steep, so keep your momentum.";
    c.length = 1350; c.gravity = -9.8f; c.hillAmp = 4.0f; c.hillFreq = 0.92f; c.roughness = 0.35f; c.fuelSpacing = 150; c.unlockCost = 700; c.seed = 4044;
    c.skyTop = {84, 124, 180}; c.skyMid = {154, 192, 226}; c.skyBottom = {230, 243, 251};
    c.sun = {255, 252, 236}; c.cloud = {246, 251, 255};
    c.mountainFar = {145, 172, 202}; c.mountainMid = {114, 148, 182}; c.mountainNear = {198, 219, 238};
    c.groundTop = {246, 251, 255}; c.groundMid = {170, 203, 230}; c.groundDeep = {84, 108, 142}; c.groundLine = {255, 255, 255};
    c.accent = {120, 204, 255}; c.dust = {238, 247, 255}; c.fog = {224, 240, 251}; c.uiAccent = {128, 212, 255};
    c.snowfall = true; c.aurora = true;
    add(c);

    c = EnvironmentConfig{};
    c.id = ENV_Volcano; c.key = "volcano"; c.name = "Cinder Ridge"; c.tagline = "Lava-lit slopes and falling embers";
    c.description = "Race across black volcanic rock beneath a burning sky. Jagged ridges make every landing count.";
    c.length = 1400; c.gravity = -9.8f; c.hillAmp = 4.3f; c.hillFreq = 0.95f; c.roughness = 0.62f; c.fuelSpacing = 150; c.unlockCost = 1200; c.seed = 5055;
    c.skyTop = {24, 15, 30}; c.skyMid = {78, 28, 42}; c.skyBottom = {222, 84, 44};
    c.sun = {255, 146, 68}; c.cloud = {90, 58, 68};
    c.mountainFar = {64, 36, 46}; c.mountainMid = {46, 29, 38}; c.mountainNear = {30, 22, 30};
    c.groundTop = {64, 48, 48}; c.groundMid = {46, 34, 38}; c.groundDeep = {24, 18, 23}; c.groundLine = {255, 112, 44};
    c.accent = {255, 122, 42}; c.dust = {128, 98, 88}; c.fog = {132, 58, 46}; c.uiAccent = {255, 116, 64};
    c.ambient = 0.16f; c.embers = true; c.lava = true;
    add(c);

    c = EnvironmentConfig{};
    c.id = ENV_Moon; c.key = "moon"; c.name = "Luna Basin"; c.tagline = "Low-gravity lunar adventure";
    c.description = "One-sixth gravity means giant, floaty jumps. Soar over craters and land like a feather... eventually.";
    c.length = 1500; c.gravity = -4.3f; c.hillAmp = 4.8f; c.hillFreq = 0.80f; c.roughness = 0.55f; c.fuelSpacing = 165; c.unlockCost = 1800; c.seed = 6066;
    c.skyTop = {5, 8, 22}; c.skyMid = {14, 20, 47}; c.skyBottom = {34, 40, 78};
    c.sun = {232, 238, 255}; c.cloud = {170, 182, 216};
    c.mountainFar = {58, 62, 84}; c.mountainMid = {43, 47, 66}; c.mountainNear = {67, 71, 92};
    c.groundTop = {190, 190, 204}; c.groundMid = {130, 130, 148}; c.groundDeep = {64, 66, 82}; c.groundLine = {228, 228, 240};
    c.accent = {126, 216, 255}; c.dust = {198, 198, 212}; c.fog = {42, 46, 76}; c.uiAccent = {150, 202, 255};
    c.ambient = 0.08f; c.stars = true; c.planet = true;
    add(c);
}

void GameManager::buildProgressionGraph() {
    progressionGraph_ = dsa::Graph(ENV_COUNT);
    // Branching progression: Countryside opens two routes that merge at Frostpeak.
    progressionGraph_.addEdge(ENV_Countryside, ENV_Desert);
    progressionGraph_.addEdge(ENV_Countryside, ENV_Forest);
    progressionGraph_.addEdge(ENV_Desert, ENV_Snow);
    progressionGraph_.addEdge(ENV_Forest, ENV_Snow);
    progressionGraph_.addEdge(ENV_Snow, ENV_Volcano);
    progressionGraph_.addEdge(ENV_Volcano, ENV_Moon);
}

void GameManager::buildAchievements() {
    achievementDefs_.clear();
    achievementDefs_.push_back({"first_steps", "First 100 Metres", "Drive at least 100 m in a single run."});
    achievementDefs_.push_back({"first_flip", "High Flyer", "Land a complete front or back flip."});
    achievementDefs_.push_back({"coin_collector", "Coin Collector", "Earn 100 coins in total."});
    achievementDefs_.push_back({"globe_trotter", "Globe Trotter", "Unlock three different environments."});
    achievementDefs_.push_back({"fleet_owner", "Fleet Owner", "Own three different vehicles."});
    achievementDefs_.push_back({"master_tuner", "Master Tuner", "Max out any upgrade to level 5."});
    achievementDefs_.push_back({"master_driver", "Course Master", "Reach the finish flag of any course."});
}

const VehicleConfig& GameManager::vehicle(int id) const {
    const VehicleConfig* v = vehicles_.find(id);
    return v ? *v : *vehicles_.find(VEH_Jeep);
}

const EnvironmentConfig& GameManager::environment(int id) const {
    const EnvironmentConfig* e = environments_.find(id);
    return e ? *e : *environments_.find(ENV_Countryside);
}

UpgradeLevels GameManager::upgradesFor(int vehicleId) const {
    return {upgradeLevel(vehicleId, UpgradeType::Engine), upgradeLevel(vehicleId, UpgradeType::Suspension),
            upgradeLevel(vehicleId, UpgradeType::Fuel)};
}

int GameManager::upgradeLevel(int vehicleId, UpgradeType type) const {
    return upgradeLevels_.getOr(vehicleId * 4 + static_cast<int>(type), 0);
}

int GameManager::upgradeCost(int vehicleId, UpgradeType type) const {
    int level = upgradeLevel(vehicleId, type);
    if (level >= 5) return 0;
    const float multiplier = 1.0f + level * 0.65f;
    return static_cast<int>(vehicle(vehicleId).upgradeBaseCost * multiplier) + level * 20;
}

bool GameManager::isVehicleOwned(int id) const { return ownedVehicles_.getOr(id, false); }

bool GameManager::buyVehicle(int id) {
    if (id < 0 || id >= VEH_COUNT || isVehicleOwned(id)) return false;
    int price = vehicle(id).price;
    if (coins_ < price) return false;
    coins_ -= price;
    ownedVehicles_[id] = true;
    selectedVehicle_ = id;
    statRef("vehiclesBought") += 1;
    save();
    return true;
}

bool GameManager::isEnvironmentUnlocked(int id) const { return unlockedEnvironments_.getOr(id, false); }

bool GameManager::canUnlockEnvironment(int id, std::string* reason) const {
    if (id < 0 || id >= ENV_COUNT) return false;
    if (isEnvironmentUnlocked(id)) return false;
    // Unlock rule follows the progression graph: at least one predecessor must be unlocked.
    dsa::DynamicArray<std::string> lockedPreds;
    bool hasUnlockedPred = false;
    for (int u = 0; u < progressionGraph_.nodeCount(); ++u) {
        if (!progressionGraph_.hasEdge(u, id)) continue;
        if (isEnvironmentUnlocked(u)) hasUnlockedPred = true;
        else lockedPreds.push_back(environment(u).name);
    }
    if (!hasUnlockedPred && lockedPreds.size() > 0) {
        if (reason) {
            *reason = "Unlock " + lockedPreds[0];
            for (std::size_t i = 1; i < lockedPreds.size(); ++i) *reason += " or " + lockedPreds[i];
            *reason += " first";
        }
        return false;
    }
    if (coins_ < environment(id).unlockCost) {
        if (reason) *reason = "Not enough coins";
        return false;
    }
    return true;
}

bool GameManager::buyEnvironment(int id) {
    if (!canUnlockEnvironment(id)) return false;
    coins_ -= environment(id).unlockCost;
    unlockedEnvironments_[id] = true;
    selectedEnvironment_ = id;
    save();
    return true;
}

bool GameManager::buyUpgrade(int vehicleId, UpgradeType type) {
    if (!isVehicleOwned(vehicleId)) return false;
    int level = upgradeLevel(vehicleId, type);
    if (level >= 5) return false;
    int cost = upgradeCost(vehicleId, type);
    if (coins_ < cost) return false;
    coins_ -= cost;
    upgradeLevels_[vehicleId * 4 + static_cast<int>(type)] = level + 1;
    save();
    return true;
}

dsa::DynamicArray<int> GameManager::routeToEnvironment(int id) const {
    return progressionGraph_.shortestPath(ENV_Countryside, id);
}

void GameManager::selectVehicle(int id) {
    if (id >= 0 && id < VEH_COUNT) { selectedVehicle_ = id; save(); }
}
void GameManager::selectEnvironment(int id) {
    if (id >= 0 && id < ENV_COUNT) { selectedEnvironment_ = id; save(); }
}

int GameManager::stat(const std::string& key) const { return stats_.getOr(key, 0); }
int& GameManager::statRef(const std::string& key) { return stats_[key]; }

bool GameManager::hasAchievement(const std::string& key) const { return stats_.getOr("ach_" + key, 0) != 0; }

bool GameManager::unlockAchievement(const std::string& key) {
    if (hasAchievement(key)) return false;
    stats_["ach_" + key] = 1;
    statRef("achievementsUnlocked") += 1;
    save();
    return true;
}

dsa::DynamicArray<AchievementView> GameManager::achievementsSorted() const {
    dsa::DynamicArray<AchievementView> views;
    for (const auto& def : achievementDefs_)
        views.push_back({def.name, def.description, hasAchievement(def.key)});
    // Insertion sort: unlocked badges first, keeping definition order inside groups.
    dsa::insertionSort(views, [](const AchievementView& a, const AchievementView& b) {
        return a.unlocked && !b.unlocked;
    });
    return views;
}

int GameManager::bestDistance(int envId) const { return stat("best_" + std::to_string(envId)); }

int GameManager::unlockedEnvironmentCount() const {
    int count = 0;
    for (int id : environmentOrder_) if (isEnvironmentUnlocked(id)) ++count;
    return count;
}

int GameManager::ownedVehicleCount() const {
    int count = 0;
    for (int id : vehicleOrder_) if (isVehicleOwned(id)) ++count;
    return count;
}

RunSummary GameManager::finalizeRun(float distance, int coinsCollected, int flipBonusCoins, int flips, bool completed) {
    RunSummary s;
    s.distance = std::max(0.0f, distance);
    s.coinsCollected = std::max(0, coinsCollected);
    s.flipBonuses = std::max(0, flipBonusCoins);
    s.flips = std::max(0, flips);
    s.completed = completed;
    s.environment = selectedEnvironment_;
    s.vehicle = selectedVehicle_;
    s.newBest = static_cast<int>(s.distance) > bestDistance(s.environment);
    s.distanceBonus = static_cast<int>(std::floor(s.distance)) * 2;
    s.completionBonus = completed ? 300 : 0;
    s.totalRewards = s.coinsCollected + s.flipBonuses + s.distanceBonus + s.completionBonus;

    coins_ += s.totalRewards;
    statRef("totalRuns") += 1;
    statRef("totalCoinsEarned") += s.totalRewards;
    statRef("totalDistance") += static_cast<int>(s.distance);
    statRef("totalFlips") += s.flips;
    int currentBest = bestDistance(s.environment);
    if (static_cast<int>(s.distance) > currentBest)
        statRef("best_" + std::to_string(s.environment)) = static_cast<int>(s.distance);
    statRef("runs_" + std::to_string(s.environment)) += 1;
    statRef("runs_" + std::to_string(s.vehicle)) += 1;

    LeaderboardEntry entry;
    entry.distance = s.distance; entry.coins = s.totalRewards; entry.environment = s.environment;
    entry.vehicle = s.vehicle; entry.completed = completed;
    entry.timestamp = static_cast<double>(statRef("totalRuns"));
    leaderboard_.push_back(entry);
    // Custom merge sort keeps the all-time table ranked by distance (descending).
    dsa::mergeSort(leaderboard_, [](const LeaderboardEntry& a, const LeaderboardEntry& b) {
        if (a.distance != b.distance) return a.distance > b.distance;
        return a.timestamp > b.timestamp;
    });
    while (leaderboard_.size() > 30) leaderboard_.pop_back();

    if (s.distance >= 100.0f) unlockAchievement("first_steps");
    if (s.flips > 0) unlockAchievement("first_flip");
    if (totalCoinsEarned() >= 100) unlockAchievement("coin_collector");
    if (s.completed) unlockAchievement("master_driver");
    save();
    return s;
}

std::string GameManager::savePath() const {
    return (std::filesystem::path(dataDirectory_) / "save" / "profile.sav").string();
}

void GameManager::save() const {
    try {
        std::filesystem::path p(savePath());
        std::filesystem::create_directories(p.parent_path());
        std::ofstream out(p, std::ios::trunc);
        if (!out) return;
        out << "HCA_SAVE 1\n";
        out << "wallet " << coins_ << "\n";
        out << "selected " << selectedVehicle_ << ' ' << selectedEnvironment_ << "\n";
        out << "settings " << settings.musicVolume << ' ' << settings.sfxVolume << ' '
            << (settings.screenShake ? 1 : 0) << ' ' << (settings.fullscreen ? 1 : 0) << "\n";
        out << "owned";
        for (int id : vehicleOrder_) out << ' ' << (isVehicleOwned(id) ? 1 : 0);
        out << "\nenvs";
        for (int id : environmentOrder_) out << ' ' << (isEnvironmentUnlocked(id) ? 1 : 0);
        out << "\nupgrades";
        for (int id : vehicleOrder_) for (int t = 0; t < 3; ++t) out << ' ' << upgradeLevel(id, static_cast<UpgradeType>(t));
        out << "\nstats " << stats_.size() << "\n";
        stats_.forEach([&out](const std::string& key, int value) { out << key << ' ' << value << '\n'; });
        out << "leaderboard " << leaderboard_.size() << "\n";
        out << std::fixed << std::setprecision(3);
        for (const auto& e : leaderboard_)
            out << e.distance << ' ' << e.coins << ' ' << e.environment << ' ' << e.vehicle << ' '
                << (e.completed ? 1 : 0) << ' ' << e.timestamp << '\n';
    } catch (...) {
        // Persistence failure must never crash gameplay.
    }
}

void GameManager::saveSettings() const {
    const_cast<GameManager*>(this)->save();
}

void GameManager::load() {
    std::ifstream in(savePath());
    if (!in) return;
    std::string tag;
    int version = 0;
    in >> tag >> version;
    if (tag != "HCA_SAVE" || version != 1) return;
    in >> tag;
    if (tag != "wallet") return;
    in >> coins_;
    in >> tag;
    if (tag != "selected") return;
    in >> selectedVehicle_ >> selectedEnvironment_;
    in >> tag;
    if (tag != "settings") return;
    int shake = 1, full = 0;
    in >> settings.musicVolume >> settings.sfxVolume >> shake >> full;
    settings.screenShake = shake != 0;
    settings.fullscreen = full != 0;
    in >> tag;
    if (tag != "owned") return;
    for (int id : vehicleOrder_) { int v = 0; in >> v; ownedVehicles_[id] = (v != 0); }
    in >> tag;
    if (tag != "envs") return;
    for (int id : environmentOrder_) { int v = 0; in >> v; unlockedEnvironments_[id] = (v != 0); }
    in >> tag;
    if (tag != "upgrades") return;
    for (int id : vehicleOrder_)
        for (int t = 0; t < 3; ++t) { int v = 0; in >> v; upgradeLevels_[id * 4 + t] = v; }
    in >> tag;
    if (tag != "stats") return;
    int statCount = 0; in >> statCount;
    for (int i = 0; i < statCount; ++i) {
        std::string key; int value = 0;
        if (!(in >> key >> value)) return;
        stats_[key] = value;
    }
    in >> tag;
    if (tag != "leaderboard") return;
    int entries = 0; in >> entries;
    leaderboard_.clear();
    for (int i = 0; i < entries; ++i) {
        LeaderboardEntry e; int done = 0;
        if (!(in >> e.distance >> e.coins >> e.environment >> e.vehicle >> done >> e.timestamp)) return;
        e.completed = done != 0;
        leaderboard_.push_back(e);
    }
    dsa::mergeSort(leaderboard_, [](const LeaderboardEntry& a, const LeaderboardEntry& b) {
        if (a.distance != b.distance) return a.distance > b.distance;
        return a.timestamp > b.timestamp;
    });
}

} // namespace hca
