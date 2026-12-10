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
