#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/LevelBrowserLayer.hpp>
#include <Geode/modify/LeaderboardsLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <algorithm>
#include <cmath>
#include <ctime>

using namespace geode::prelude;

class RainbowSnowController : public CCNode {
public:
    float m_hue = 0.f;

    static RainbowSnowController* create(CCParticleSnow* snow) {
        auto ret = new RainbowSnowController();
        if (ret && ret->initWithSnow(snow)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    ~RainbowSnowController() override {
        CC_SAFE_RELEASE_NULL(m_snow);
    }

    bool initWithSnow(CCParticleSnow* snow) {
        if (!CCNode::init() || !snow) {
            return false;
        }
        m_snow = snow;
        CC_SAFE_RETAIN(m_snow);
        scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        if (!m_snow || !m_snow->getParent()) {
            return;
        }

        if (!Mod::get()->getSettingValue<bool>("rainbow-snow")) {
            return;
        }

        float safeDt = std::min(dt, 0.05f);
        m_hue += safeDt * 0.25f;
        if (m_hue >= 1.f) {
            m_hue -= std::floor(m_hue);
        }

        float r = std::clamp(0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.0f)), 0.f, 1.f);
        float g = std::clamp(0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.3333333f)), 0.f, 1.f);
        float b = std::clamp(0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.6666667f)), 0.f, 1.f);

        ccColor4F rgba { r, g, b, 1.f };
        m_snow->setStartColor(rgba);
        m_snow->setEndColor(rgba);
    }

private:
    CCParticleSnow* m_snow = nullptr;
};

static bool isSnowEnabledBySchedule() {
    auto schedule = Mod::get()->getSettingValue<std::string>("snow-schedule");
    if (schedule == "All year round") {
        return true;
    }

    std::time_t now = std::time(nullptr);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif

    if (schedule == "December only") {
        return localTime.tm_mon == 11;
    }
    if (schedule == "Northern Winter") {
        return localTime.tm_mon == 11 || localTime.tm_mon == 0 || localTime.tm_mon == 1;
    }
    if (schedule == "Southern Winter") {
        return localTime.tm_mon == 5 || localTime.tm_mon == 6 || localTime.tm_mon == 7;
    }
    return false;
}

static void applyBaseColor(CCParticleSnow* snow) {
    if (!snow) {
        return;
    }

    auto mod = Mod::get();
    bool rainbow = mod->getSettingValue<bool>("rainbow-snow");
    auto color = mod->getSettingValue<ccColor3B>("snow-color");

    if (rainbow) {
        ccColor4F rgba { 1.f, 0.25f, 0.25f, 1.f };
        snow->setStartColor(rgba);
        snow->setEndColor(rgba);
    } else {
        ccColor4F rgba { color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f };
        snow->setStartColor(rgba);
        snow->setEndColor(rgba);
    }
}

static void spawnFreshSnowForMenu(CCNode* target) {
    if (!target || !isSnowEnabledBySchedule()) {
        return;
    }

    if (auto oldSnow = target->getChildByID("snow-effect"_spr)) {
        oldSnow->removeFromParent();
    }

    auto snow = CCParticleSnow::create();
    if (!snow) {
        return;
    }

    auto mod = Mod::get();
    auto winSize = CCDirector::get()->getWinSize();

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

    snow->setEmissionRate(snow->getEmissionRate() * density);
    applyBaseColor(snow);

    if (auto controller = RainbowSnowController::create(snow)) {
        controller->setID("rainbow-snow-controller"_spr);
        snow->addChild(controller);
    }

    target->addChild(snow, 99);
}

static void clearSnowOnScene(CCNode* layer) {
    if (!layer) {
        return;
    }
    if (auto snow = layer->getChildByID("snow-effect"_spr)) {
        snow->removeFromParent();
    }
}

$on_mod(Loaded) {
    listenForSettingChanges<bool>("rainbow-snow", [](bool) {
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene) return;
        if (auto snow = typeinfo_cast<CCParticleSnow*>(scene->getChildByID("snow-effect"_spr))) {
            applyBaseColor(snow);
        }
    });
    listenForSettingChanges<ccColor3B>("snow-color", [](ccColor3B) {
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene) return;
        if (auto snow = typeinfo_cast<CCParticleSnow*>(scene->getChildByID("snow-effect"_spr))) {
            applyBaseColor(snow);
        }
    });
}

class $modify(SnowMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowLevelSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowLevelBrowserLayer, LevelBrowserLayer) {
    bool init(GJSearchObject* obj) {
        if (!LevelBrowserLayer::init(obj)) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowLeaderboardsLayer, LeaderboardsLayer) {
    bool init(LeaderboardType type, LeaderboardStat stat) {
        if (!LeaderboardsLayer::init(type, stat)) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowProfilePage, ProfilePage) {
    bool init(int accountID, bool ownProfile) {
        if (!ProfilePage::init(accountID, ownProfile)) return false;
        spawnFreshSnowForMenu(this);
        return true;
    }
};

class $modify(SnowPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        clearSnowOnScene(this);
        return PlayLayer::init(level, dontCreateObjects);
    }
};

class $modify(SnowLevelEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool noManage) {
        clearSnowOnScene(this);
        return LevelEditorLayer::init(level, noManage);
    }
};
