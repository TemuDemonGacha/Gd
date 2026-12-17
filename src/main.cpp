#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include "DoorLayer.hpp"
#include "Achievements.hpp"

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
        } else {
            auto newMenu = CCMenu::create();
            auto win = CCDirector::get()->getWinSize();
            newMenu->setPosition({win.width - 55.f, 30.f});
            newMenu->addChild(btn);
            this->addChild(newMenu);
        }
        return true;
    }

    void onDoor(CCObject*) {
        CCDirector::get()->pushScene(
            CCTransitionFade::create(0.5f, DoorLayer::scene()));
    }
};

// Swaps the cube texture for the equipped achievement cube, only inside
// levels opened from the door. Purely visual and local.
static void applyDoorCube(PlayerObject* p) {
    if (g_doorSection.empty() || !p || !p->m_iconSprite) return;
    auto cube = equippedCube();
    if (cube.empty()) return;
    // only the cube form, not ship/ball/ufo/wave/robot/spider/swing
    if (p->m_isShip || p->m_isBall || p->m_isBird || p->m_isDart ||
        p->m_isRobot || p->m_isSpider || p->m_isSwing) return;

    auto path = (Mod::get()->getResourcesDir() / "cubes" / (cube + ".png")).string();
    auto tex = CCTextureCache::sharedTextureCache()->addImage(path.c_str(), false);
    if (!tex) return;

    auto size = tex->getContentSize();
    p->m_iconSprite->setTexture(tex);
    p->m_iconSprite->setTextureRect({0, 0, size.width, size.height});
    p->m_iconSprite->setScale(30.f / size.width);
    if (p->m_iconSpriteSecondary) p->m_iconSpriteSecondary->setVisible(false);
    if (p->m_iconGlow) p->m_iconGlow->setVisible(false);
}

class $modify(DoorPlayerObject, PlayerObject) {
    void updatePlayerFrame(int frame) {
        PlayerObject::updatePlayerFrame(frame);
        applyDoorCube(this);
    }
};

class $modify(DoorPlayLayer, PlayLayer) {
    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        applyDoorCube(m_player1);
        applyDoorCube(m_player2);
    }

    void levelComplete() {
        PlayLayer::levelComplete();
        if (g_doorSection == "full") achUnlock("full_clear");
        else if (g_doorSection == "coins") achUnlock("coin_hunt");
    }

    void onQuit() {
        g_doorSection.clear();
        PlayLayer::onQuit();
    }
};
