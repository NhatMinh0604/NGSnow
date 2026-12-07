#include <Geode/Geode.hpp>
#include <Geode/modify/CCScene.hpp>
#include <algorithm>
#include <cstring>
#include <ctime>
#include <typeinfo>

using namespace geode::prelude;

namespace {
    constexpr int SNOW_TAG = 987654;
    constexpr int MAX_SNOW_PARTICLES = 600;

    bool allowSnowByDate(const std::string& mode) {
        if (mode == "All year round") {
            return true;
        }

        std::time_t rawTime = std::time(nullptr);
        std::tm tmBuf{};
#ifdef _WIN32
        if (localtime_s(&tmBuf, &rawTime) != 0) {
            return false;
        }
#else
        if (localtime_r(&rawTime, &tmBuf) == nullptr) {
            return false;
        }
#endif

        if (mode == "Winter only") {
            return tmBuf.tm_mon == 11 || tmBuf.tm_mon == 0 || tmBuf.tm_mon == 1;
        }
        if (mode == "December only") {
            return tmBuf.tm_mon == 11;
        }
        return false;
    }

    bool hasGameplayLayer(CCScene* scene) {
        if (!scene) {
            return false;
        }
        for (auto* child : scene->getChildrenExt()) {
            if (!child) {
                continue;
            }
            const char* typeName = typeid(*child).name();
            if (std::strstr(typeName, "PlayLayer") || std::strstr(typeName, "LevelEditorLayer")) {
                return true;
            }
        }
        return false;
    }

    void addSnow(CCScene* scene) {
        if (!scene || hasGameplayLayer(scene) || scene->getChildByTag(SNOW_TAG)) {
            return;
        }

        auto* mod = Mod::get();
        if (!allowSnowByDate(mod->getSettingValue<std::string>("snow-schedule"))) {
            return;
        }

        auto snow = CCParticleSnow::create();
        if (!snow) {
            return;
        }

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        float speedScale = static_cast<float>(mod->getSettingValue<double>("snow-speed"));
        float windX = static_cast<float>(mod->getSettingValue<double>("wind-direction"));
        float densityScale = static_cast<float>(mod->getSettingValue<double>("snow-density"));
        auto rgb = mod->getSettingValue<ccColor3B>("snow-color");

        ccColor4F color4{rgb.r / 255.f, rgb.g / 255.f, rgb.b / 255.f, 1.f};
        auto gravity = snow->getGravity();
        gravity.x += windX;

        int total = static_cast<int>(snow->getTotalParticles() * densityScale);
        total = std::clamp(total, 10, MAX_SNOW_PARTICLES);

        snow->setTag(SNOW_TAG);
        snow->setPosition({winSize.width * 0.5f, winSize.height});
        snow->setPosVar({winSize.width * 0.5f, 0.f});
        snow->setSpeed(snow->getSpeed() * speedScale);
        snow->setSpeedVar(snow->getSpeedVar() * speedScale);
        snow->setGravity(gravity);
        snow->setStartColor(color4);
        snow->setEndColor(color4);
        snow->setTotalParticles(total);
        snow->setEmissionRate(snow->getEmissionRate() * densityScale);
        snow->setZOrder(999);

        scene->addChild(snow);
    }
}

class $modify(NGSnowSceneHook, CCScene) {
    bool init() {
        if (!CCScene::init()) {
            return false;
        }
        addSnow(this);
        return true;
    }
};
