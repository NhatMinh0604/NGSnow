#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <ctime>
#include <string>

using namespace geode::prelude;

bool shouldShowSnow() {
    auto mode = Mod::get()->getSettingValue<std::string>("snow-mode");
    if (mode == "December only") {
        std::time_t now = std::time(nullptr);
        std::tm localTm{};
#if defined(_WIN32)
        localtime_s(&localTm, &now);
#else
        localtime_r(&now, &localTm);
#endif
        return localTm.tm_mon == 11;
    }
    return true;
}

void addSnowEffect(CCNode* parent) {
    if (!parent || !shouldShowSnow() || parent->getChildByID("simple-snow-particles"_spr)) {
        return;
    }

    auto snow = CCParticleSnow::create();
    if (!snow) {
        return;
    }

    auto winSize = CCDirector::sharedDirector()->getWinSize();

    snow->setPosition({ winSize.width / 2.f, winSize.height });
    snow->setPosVar({ winSize.width / 2.f, 0.f });

    snow->setLife(8.f);
    snow->setLifeVar(2.f);
    snow->setGravity({ 0.f, -15.f });
    snow->setSpeed(45.f);
    snow->setSpeedVar(20.f);
    snow->setStartSize(6.f);
    snow->setStartSizeVar(3.f);
    snow->setEndSize(4.f);
    snow->setEmissionRate(35.f);
    snow->setID("simple-snow-particles"_spr);

    parent->addChild(snow, 999);
}

class $modify(SnowMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        addSnowEffect(this);
        return true;
    }
};

class $modify(SnowLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        addSnowEffect(this);
        return true;
    }
};

class $modify(SnowCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        addSnowEffect(this);
        return true;
    }
};