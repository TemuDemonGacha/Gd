#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "DoorLayer.hpp"

using namespace geode::prelude;

class $modify(DoorMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        CCNode* sprite = nullptr;
        if (CCSpriteFrameCache::get()->spriteFrameByName("secretDoorBtn_open_001.png")) {
            sprite = CCSprite::createWithSpriteFrameName("secretDoorBtn_open_001.png");
        } else {
            sprite = ButtonSprite::create("Door");
        }

        auto btn = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(DoorMenuLayer::onDoor));
        btn->setID("door-button"_spr);

        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onDoor(CCObject*) {
        CCDirector::get()->pushScene(
            CCTransitionFade::create(0.5f, DoorLayer::scene()));
    }
};
