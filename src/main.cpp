#include <Geode/Geode.hpp>
#include <Geode/modify/CCScene.hpp>
#include <cstring>
#include <ctime>
#include <typeinfo>

using namespace geode::prelude;

namespace {
    constexpr int SNOW_NODE_TAG = 987654;

    bool shouldShowSnow() {
        auto mode = Mod::get()->getSettingValue<std::string>("snow-schedule");
        if (mode == "All year round") {
            return true;
        }

        std::time_t now = std::time(nullptr);
        std::tm localTime{};
#ifdef _WIN32
        if (localtime_s(&localTime, &now) == 0 && localTime.tm_mon == 11) {
            return true;
        }
#else
        if (localtime_r(&now, &localTime) != nullptr && localTime.tm_mon == 11) {
            return true;
        }
#endif

        return false;
    }

    ccColor4F getSnowColor() {
        auto colorName = Mod::get()->getSettingValue<std::string>("snow-color");
        if (colorName == "Ice Blue") return {0.72f, 0.90f, 1.0f, 1.0f};
        if (colorName == "Cyan")     return {0.45f, 0.95f, 0.95f, 1.0f};
        if (colorName == "Pink")     return {1.0f, 0.72f, 0.85f, 1.0f};
        if (colorName == "Gold")     return {1.0f, 0.88f, 0.45f, 1.0f};
        return {1.0f, 1.0f, 1.0f, 1.0f};
    }

    bool isGameplayScene(CCScene* scene) {
        if (!scene) return false;

        for (auto* node : scene->getChildrenExt()) {
            if (!node) continue;
            const char* name = typeid(*node).name();
            if (std::strstr(name, "PlayLayer") != nullptr || std::strstr(name, "LevelEditorLayer") != nullptr) {
                return true;
            }
        }
        return false;
    }

    void attachSnowToScene(CCScene* scene) {
        if (!scene || !shouldShowSnow() || isGameplayScene(scene)) {
            return;
        }
        if (scene->getChildByTag(SNOW_NODE_TAG) != nullptr) {
            return;
        }

        float speedMultiplier = Mod::get()->getSettingValue<double>("snow-speed");
        float windForce = Mod::get()->getSettingValue<double>("wind-direction");
        float densityMultiplier = Mod::get()->getSettingValue<double>("snow-density");

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto snow = CCParticleSnow::create();
        if (!snow) return;

        snow->setTag(SNOW_NODE_TAG);
        snow->setPosition({winSize.width / 2.f, winSize.height});
        snow->setPosVar({winSize.width / 2.f, 0.f});

        snow->setSpeed(snow->getSpeed() * speedMultiplier);
        snow->setSpeedVar(snow->getSpeedVar() * speedMultiplier);

        auto gravity = snow->getGravity();
        gravity.x += windForce;
        snow->setGravity(gravity);

        auto snowColor = getSnowColor();
        snow->setStartColor(snowColor);
        snow->setEndColor(snowColor);

        int baseTotal = static_cast<int>(snow->getTotalParticles());
        int newTotal = static_cast<int>(baseTotal * densityMultiplier);
        if (newTotal < 10) newTotal = 10;
        snow->setTotalParticles(newTotal);
        snow->setEmissionRate(snow->getEmissionRate() * densityMultiplier);

        snow->setZOrder(999);
        scene->addChild(snow);
    }
}

class $modify(SnowCCScene, CCScene) {
    bool init() {
        if (!CCScene::init()) {
            return false;
        }
        attachSnowToScene(this);
        return true;
    }
};
