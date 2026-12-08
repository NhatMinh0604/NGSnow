#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <ctime>

using namespace geode::prelude;

static bool isSnowActive() {
    auto schedule = Mod::get()->getSettingValue<std::string>("snow-schedule");
    if (schedule == "All year round") {
        return true;
    }

    std::time_t now = std::time(nullptr);
    std::tm tmLocal{};
#ifdef _WIN32
    localtime_s(&tmLocal, &now);
#else
    localtime_r(&now, &tmLocal);
#endif

    if (schedule == "December only") {
        return tmLocal.tm_mon == 11;
    }
    if (schedule == "Winter only") {
        return tmLocal.tm_mon == 11 || tmLocal.tm_mon == 0 || tmLocal.tm_mon == 1;
    }
    return false;
}

static void applySnowSettings(CCParticleSnow* snow) {
    auto mod = Mod::get();
    auto winSize = CCDirector::get()->getWinSize();
    auto color = mod->getSettingValue<ccColor3B>("snow-color");

    float speed = static_cast<float>(mod->getSettingValue<double>("snow-speed"));
    float wind = static_cast<float>(mod->getSettingValue<double>("wind-direction"));
    float density = static_cast<float>(mod->getSettingValue<double>("snow-density"));

    snow->setID("snow-effect"_spr);
    snow->setPosition({ winSize.width * 0.5f, winSize.height });
    snow->setPosVar({ winSize.width * 0.5f, 0.f });
    snow->setSpeed(snow->getSpeed() * speed);
    snow->setSpeedVar(snow->getSpeedVar() * speed);

    auto gravity = snow->getGravity();
    gravity.x += wind;
    snow->setGravity(gravity);

    ccColor4F rgba { color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f };
    snow->setStartColor(rgba);
    snow->setEndColor(rgba);
    snow->setEmissionRate(snow->getEmissionRate() * density);
}

static void attachSnowToLayer(CCLayer* layer) {
    if (!layer || !isSnowActive()) {
        return;
    }
    if (layer->getChildByID("snow-effect"_spr)) {
        return;
    }

    auto snow = CCParticleSnow::create();
    if (!snow) {
        return;
    }

    applySnowSettings(snow);
    layer->addChild(snow, 99);
}

class $modify(SnowMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }
        attachSnowToLayer(this);
        return true;
    }
};

class $modify(SnowCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) {
            return false;
        }
        attachSnowToLayer(this);
        return true;
    }
};

class $modify(SnowLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) {
            return false;
        }
        attachSnowToLayer(this);
        return true;
    }
};
