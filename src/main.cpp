#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/LeaderboardsLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelEditorLayer.hpp>
#include <algorithm>
#include <cmath>
#include <ctime>

using namespace geode::prelude;

class RainbowSnowUpdater : public CCNode {
public:
    float m_hue = 0.f;

    static RainbowSnowUpdater* create(CCParticleSnow* particle) {
        auto ret = new RainbowSnowUpdater();
        if (ret && ret->initWithParticle(particle)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    ~RainbowSnowUpdater() override {
        CC_SAFE_RELEASE_NULL(m_particle);
    }

    bool initWithParticle(CCParticleSnow* particle) {
        if (!CCNode::init() || !particle) {
            return false;
        }
        m_particle = particle;
        CC_SAFE_RETAIN(m_particle);
        scheduleUpdate();
        return true;
    }

    void update(float dt) override {
        if (!m_particle || !m_particle->getParent()) {
            return;
        }

        if (!Mod::get()->getSettingValue<bool>("rainbow-snow")) {
            return;
        }

        float safeDt = std::min(dt, 0.1f);
        m_hue += safeDt * 0.2f;
        if (m_hue >= 1.f) {
            m_hue -= std::floor(m_hue);
        }

        float rFloat = 0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.0f));
        float gFloat = 0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.3333333f));
        float bFloat = 0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.6666667f));

        ccColor3B rgb {
            static_cast<GLubyte>(std::clamp(rFloat * 255.f, 0.f, 255.f)),
            static_cast<GLubyte>(std::clamp(gFloat * 255.f, 0.f, 255.f)),
            static_cast<GLubyte>(std::clamp(bFloat * 255.f, 0.f, 255.f))
        };

        m_particle->setColor(rgb);
    }

private:
    CCParticleSnow* m_particle = nullptr;
};

static CCParticleSnow* s_sharedSnow = nullptr;
static float s_baseSpeed = 0.f;
static float s_baseSpeedVar = 0.f;
static float s_baseGravityX = 0.f;
static float s_baseEmission = 0.f;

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
    if (schedule == "Winter only") {
        return localTime.tm_mon == 11 || localTime.tm_mon == 0 || localTime.tm_mon == 1;
    }
    return false;
}

static void syncSnowSettings(CCParticleSnow* snow) {
    auto mod = Mod::get();
    auto winSize = CCDirector::get()->getWinSize();
    auto color = mod->getSettingValue<ccColor3B>("snow-color");
    bool rainbow = mod->getSettingValue<bool>("rainbow-snow");

    float speed = static_cast<float>(mod->getSettingValue<double>("snow-speed"));
    float wind = static_cast<float>(mod->getSettingValue<double>("wind-direction"));
    float density = static_cast<float>(mod->getSettingValue<double>("snow-density"));

    snow->setPosition({ winSize.width * 0.5f, winSize.height });
    snow->setPosVar({ winSize.width * 0.5f, 0.f });
    snow->setSpeed(s_baseSpeed * speed);
    snow->setSpeedVar(s_baseSpeedVar * speed);

    auto gravity = snow->getGravity();
    gravity.x = s_baseGravityX + wind;
    snow->setGravity(gravity);

    snow->setEmissionRate(s_baseEmission * density);

    if (!rainbow) {
        ccColor4F rgba { color.r / 255.f, color.g / 255.f, color.b / 255.f, 1.f };
        snow->setStartColor(rgba);
        snow->setEndColor(rgba);
        snow->setColor({ 255, 255, 255 });
    } else {
        snow->setStartColor({ 1.f, 1.f, 1.f, 1.f });
        snow->setEndColor({ 1.f, 1.f, 1.f, 1.f });
    }
}

static CCParticleSnow* getSharedSnow() {
    if (!s_sharedSnow) {
        s_sharedSnow = CCParticleSnow::create();
        if (!s_sharedSnow) {
            return nullptr;
        }
        s_sharedSnow->retain();
        s_sharedSnow->setID("snow-effect"_spr);

        s_baseSpeed = s_sharedSnow->getSpeed();
        s_baseSpeedVar = s_sharedSnow->getSpeedVar();
        s_baseGravityX = s_sharedSnow->getGravity().x;
        s_baseEmission = s_sharedSnow->getEmissionRate();

        if (auto updater = RainbowSnowUpdater::create(s_sharedSnow)) {
            s_sharedSnow->addChild(updater);
        }
    }
    return s_sharedSnow;
}

static void detachSnow() {
    if (s_sharedSnow && s_sharedSnow->getParent()) {
        s_sharedSnow->removeFromParentAndCleanup(false);
    }
}

static void attachSnowToMenu(CCNode* target) {
    if (!target || !isSnowEnabledBySchedule()) {
        detachSnow();
        return;
    }

    auto snow = getSharedSnow();
    if (!snow) {
        return;
    }

    syncSnowSettings(snow);

    if (snow->getParent() != target) {
        if (snow->getParent()) {
            snow->removeFromParentAndCleanup(false);
        }
        target->addChild(snow, 99);
    }
}

class $modify(SnowMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        attachSnowToMenu(this);
        return true;
    }
};

class $modify(SnowCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        attachSnowToMenu(this);
        return true;
    }
};

class $modify(SnowLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        attachSnowToMenu(this);
        return true;
    }
};

class $modify(SnowGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;
        attachSnowToMenu(this);
        return true;
    }
};

class $modify(SnowLevelSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;
        attachSnowToMenu(this);
        return true;
    }
};

class $modify(SnowLeaderboardsLayer, LeaderboardsLayer) {
    bool init(LeaderboardType type, LeaderboardStat stat) {
        if (!LeaderboardsLayer::init(type, stat)) return false;
        attachSnowToMenu(this);
        return true;
    }
};

class $modify(SnowProfilePage, ProfilePage) {
    bool init(int accountID, bool ownProfile) {
        if (!ProfilePage::init(accountID, ownProfile)) return false;
        attachSnowToMenu(this);
        return true;
    }
};

class $modify(SnowPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        detachSnow();
        return PlayLayer::init(level, dontCreateObjects);
    }
};

class $modify(SnowLevelEditorLayer, LevelEditorLayer) {
    bool init(GJGameLevel* level, bool noManage) {
        detachSnow();
        return LevelEditorLayer::init(level, noManage);
    }
};
