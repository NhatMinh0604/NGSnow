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
        if (localtime_s(&localTime, &now) != 0) {
            return false;
        }
#else
        if (localtime_r(&now, &localTime) == nullptr) {
            return false;
        }
#endif

        // tm_mon: 0 = Tháng 1, 1 = Tháng 2, ..., 11 = Tháng 12
        if (mode == "Winter only") {
            return localTime.tm_mon == 11 || localTime.tm_mon == 0 || localTime.tm_mon == 1;
        }

        if (mode == "December only") {
            return localTime.tm_mon == 11;
        }

        return false;
    }

    ccColor4F getSnowColor() {
        auto color = Mod::get()->getSettingValue<ccColor3B>("snow-color");
        return {
            color.r / 255.f,
            color.g / 255.f,
            color.b / 255.f,
            1.0f
        };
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
