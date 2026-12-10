#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <Geode/modify/LevelSearchLayer.hpp>
#include <Geode/modify/LeaderboardsLayer.hpp>
#include <Geode/modify/ProfilePage.hpp>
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
            unscheduleUpdate();
            return;
        }

        m_hue += dt * 0.25f;
        if (m_hue > 1.f) {
            m_hue -= std::floor(m_hue);
        }

        float r = 0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.0f));
        float g = 0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.3333333f));
        float b = 0.5f + 0.5f * std::cos(6.2831853f * (m_hue + 0.6666667f));

        ccColor4F rgba { r, g, b, 1.f };
        m_particle->setStartColor(rgba);
        m_particle->setEndColor(rgba);
    }

private:
    CCParticleSnow* m_particle = nullptr;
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
    if (schedule == "Winter only") {
        return localTime.tm_mon == 11 || localTime.tm_mon == 0 || localTime.tm_mon == 1;
    }
    return false;
}

static void attachSnow(CCNode* target) {
    if (!target || !isSnowEnabledBySchedule()) {
        return;
    }
    if (target->getChildByID("snow-effect"_spr)) {
        return;
    }

    auto snow = CCParticleSnow::create();
    if (!snow) {
        return;
    }

    auto mod = Mod::get();
    auto winSize = CCDirector::get()->getWinSize();
    auto color = mod->getSettingValue<ccColor3B>("snow-color");
    bool rainbow = mod->getSettingValue<bool>("rainbow-snow");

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

    if (rainbow) {
        if (auto updater = RainbowSnowUpdater::create(snow)) {
            snow->addChild(updater);
        }
    }

    target->addChild(snow, 99);
}

class $modify(SnowMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        attachSnow(this);
        return true;
    }
};

class $modify(SnowCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;
        attachSnow(this);
        return true;
    }
};

class $modify(SnowLevelSelectLayer, LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) return false;
        attachSnow(this);
        return true;
    }
};

class $modify(SnowGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;
        attachSnow(this);
        return true;
    }
};

class $modify(SnowLevelSearchLayer, LevelSearchLayer) {
    bool init(int type) {
        if (!LevelSearchLayer::init(type)) return false;
        attachSnow(this);
        return true;
    }
};

class $modify(SnowLeaderboardsLayer, LeaderboardsLayer) {
    bool init(LeaderboardType type, LeaderboardStat stat) {
        if (!LeaderboardsLayer::init(type, stat)) return false;
        attachSnow(this);
        return true;
    }
};

class $modify(SnowProfilePage, ProfilePage) {
    bool init(int accountID, bool ownProfile) {
        if (!ProfilePage::init(accountID, ownProfile)) return false;
        attachSnow(this);
        return true;
    }
};
