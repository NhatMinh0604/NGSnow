#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <ctime>

using namespace geode::prelude;

bool shouldShowSnow() {
    auto mode = Mod::get()->getSettingValue<std::string>("snow-schedule");
    if (mode == "All year round") {
        return true;
    }

    // "December only"
    std::time_t now = std::time(nullptr);
    std::tm* localTime = std::localtime(&now);
    if (localTime && localTime->tm_mon == 11) { // tm_mon starts at 0 (11 = December)
        return true;
    }

    return false;
}

class $modify(SnowMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        if (shouldShowSnow()) {
            auto winSize = CCDirector::sharedDirector()->getWinSize();
            auto snow = CCParticleSnow::create();
            snow->setPosition({winSize.width / 2.f, winSize.height});
            snow->setPosVar({winSize.width / 2.f, 0.f});
            snow->setZOrder(100);
            this->addChild(snow);
        }

        return true;
    }
};
