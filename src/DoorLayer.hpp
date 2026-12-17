#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

// Layer reached through the door. Shows two sections:
// "Full Versions" (resources/full) and "More Coins" (resources/coins).
class DoorLayer : public CCLayer {
protected:
    CCNode* m_listRoot = nullptr;
    std::string m_section = "full";

    bool init() override;
    void keyBackClicked() override;

    void onBack(CCObject*);
    void onSection(CCObject*);
    void onPlay(CCObject*);
    void onEquip(CCObject*);
    void refreshList();

public:
    static DoorLayer* create();
    static CCScene* scene();
};
