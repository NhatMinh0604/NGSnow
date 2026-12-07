#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/GarageLayer.hpp>
#include <ctime>
#include <algorithm>

using namespace geode::prelude;

bool checkSchedule() {
    auto schedule = Mod::get()->getSettingValue<std::string>("snow-schedule");
    if (schedule == "All year round") return true;

    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    if (!now) return false;

    if (schedule == "December only") {
        return now->tm_mon == 11;
    }
    if (schedule == "Winter only") {
        return now->tm_mon == 11 || now->tm_mon == 0 || now->tm_mon == 1;
    }
    return false;
}

void spawnSnow(CCLayer* layer) {
    if (!layer || !checkSchedule()) return;
    if (layer->getChildByID("ngsnow-particles"_spr)) return;

    auto snow = CCParticleSnow::create();
    if (!snow) return;

    auto winSize = CCDirector::get()->getWinSize();
    auto mod = Mod::get();

    float speed = static_cast<float>(mod->getSettingValue<double>("snow-speed"));
    float wind = static_cast<float>(mod->getSettingValue<double>("wind-direction"));
    float density = static_cast<float>(mod->getSettingValue<double>("snow-density"));
    auto color = mod->getSettingValue<ccColor3B>("snow-color");

    snow->setID("ngsnow-particles"_spr);
    snow->setPosition({ winSize.width / 2.f, winSize.height });
    snow->setPosVar({ winSize.width / 2.f, 0.f });

    snow->setSpeed(snow->getSpeed() * speed);
    snow->setSpeedVar(snow->getSpeedVar() * speed);

    auto gravity = snow->getGravity();
    gravity.x += wind;
    snow->setGravity(gravity);

    ccColor4F startColor = { color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f };
    snow->setStartColor(startColor);
    snow->setEndColor(startColor);

    int total = std::clamp(static_cast<int>(snow->getTotalParticles() * density), 10, 600);
    snow->setTotalParticles(total);
    snow->setEmissionRate(snow->getEmissionRate() * density);

    layer->addChild(snow, 99);
}

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        spawnSnow(this);
        return true;
    }
};

class $modify(CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        spawnSnow(this);
        return true;
    }
};

class $modify(LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        spawnSnow(this);
        return true;
    }
};

class $modify(LevelBrowserLayer) {
    bool init(GJSearchObject* search) {
        if (!LevelBrowserLayer::init(search)) return false;
        spawnSnow(this);
        return true;
    }
};

class $modify(GarageLayer) {
    bool init() {
        if (!GarageLayer::init()) return false;
        spawnSnow(this);
        return true;
    }
};
