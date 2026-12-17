#include "DoorLayer.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <algorithm>

namespace {
    // Reads the text between <s>...</s> that follows <k>KEY</k> in a .gmd file.
    std::string gmdValue(std::string const& data, std::string const& key) {
        auto marker = "<k>" + key + "</k><s>";
        auto start = data.find(marker);
        if (start == std::string::npos) return "";
        start += marker.size();
        auto end = data.find("</s>", start);
        if (end == std::string::npos) return "";
        return data.substr(start, end - start);
    }

    std::vector<std::filesystem::path> listLevels(std::string const& section) {
        std::vector<std::filesystem::path> out;
        std::error_code ec;
        auto dir = Mod::get()->getResourcesDir() / section;
        if (!std::filesystem::exists(dir, ec)) return out;
        for (auto const& e : std::filesystem::directory_iterator(dir, ec)) {
            if (e.path().extension() == ".gmd") out.push_back(e.path());
        }
        std::sort(out.begin(), out.end());
        return out;
    }
}

DoorLayer* DoorLayer::create() {
    auto ret = new DoorLayer();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

CCScene* DoorLayer::scene() {
    auto scene = CCScene::create();
    scene->addChild(DoorLayer::create());
    return scene;
}

bool DoorLayer::init() {
    if (!CCLayer::init()) return false;

    auto win = CCDirector::get()->getWinSize();

    auto bg = CCSprite::create("GJ_gradientBG.png");
    if (bg) {
        bg->setAnchorPoint({0, 0});
        bg->setScaleX(win.width / bg->getContentWidth());
        bg->setScaleY(win.height / bg->getContentHeight());
        bg->setColor({20, 20, 60});
        bg->setZOrder(-2);
        this->addChild(bg);
    }

    auto title = CCLabelBMFont::create("The Door", "goldFont.fnt");
    title->setPosition({win.width / 2, win.height - 25});
    this->addChild(title);

    // Back button
    auto backMenu = CCMenu::create();
    backMenu->setPosition({0, 0});
    auto backSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    auto backBtn = CCMenuItemSpriteExtra::create(backSpr, this, menu_selector(DoorLayer::onBack));
    backBtn->setPosition({25, win.height - 25});
    backMenu->addChild(backBtn);
    this->addChild(backMenu);

    // Section buttons
    auto secMenu = CCMenu::create();
    secMenu->setPosition({win.width / 2, win.height - 60});
    auto fullBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Full Version"), this, menu_selector(DoorLayer::onSection));
    fullBtn->setTag(0);
    auto coinBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("More Coins"), this, menu_selector(DoorLayer::onSection));
    coinBtn->setTag(1);
    secMenu->addChild(fullBtn);
    secMenu->addChild(coinBtn);
    secMenu->alignItemsHorizontallyWithPadding(10.f);
    this->addChild(secMenu);

    m_listRoot = CCNode::create();
    this->addChild(m_listRoot);
    this->refreshList();

    this->setKeypadEnabled(true);
    return true;
}

void DoorLayer::refreshList() {
    m_listRoot->removeAllChildren();
    auto win = CCDirector::get()->getWinSize();

    auto files = listLevels(m_section);
    if (files.empty()) {
        auto lbl = CCLabelBMFont::create(
            "No levels here yet.\nPut .gmd files in resources/" , "bigFont.fnt");
        lbl->setString(("No levels here yet.\nAdd .gmd files to resources/" + m_section).c_str());
        lbl->setScale(0.5f);
        lbl->setPosition({win.width / 2, win.height / 2 - 20});
        m_listRoot->addChild(lbl);
        return;
    }

    auto menu = CCMenu::create();
    menu->setPosition({0, 0});
    m_listRoot->addChild(menu);

    float y = win.height - 105;
    int idx = 0;
    for (auto const& file : files) {
        std::string name = file.stem().string();
        auto lbl = CCLabelBMFont::create(name.c_str(), "bigFont.fnt");
        lbl->limitLabelWidth(200.f, 0.6f, 0.2f);
        lbl->setAnchorPoint({0, 0.5f});
        lbl->setPosition({win.width / 2 - 140, y});
        m_listRoot->addChild(lbl);

        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Play", 50, true, "goldFont.fnt", "GJ_button_01.png", 25.f, 0.6f),
            this, menu_selector(DoorLayer::onPlay));
        btn->setTag(idx);
        btn->setPosition({win.width / 2 + 120, y});
        menu->addChild(btn);

        y -= 32.f;
        idx++;
        if (y < 30.f) break; // simple cap; add a scroll list later
    }
}

void DoorLayer::onSection(CCObject* sender) {
    m_section = sender->getTag() == 0 ? "full" : "coins";
    this->refreshList();
}

void DoorLayer::onPlay(CCObject* sender) {
    auto files = listLevels(m_section);
    int idx = sender->getTag();
    if (idx < 0 || idx >= (int)files.size()) return;

    std::ifstream in(files[idx], std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    auto data = ss.str();

    auto levelString = gmdValue(data, "k4");
    if (levelString.empty()) {
        FLAlertLayer::create("Error", "This .gmd file has no level data.", "OK")->show();
        return;
    }
    auto name = gmdValue(data, "k2");
    if (name.empty()) name = files[idx].stem().string();

    // Local level (ID 0): never uploaded, never tied to your account.
    auto level = GJGameLevel::create();
    level->m_levelName = name;
    level->m_levelString = levelString;
    level->m_levelType = GJLevelType::Local;
    level->m_levelID = 0;

    auto scene = PlayLayer::scene(level, false, false);
    CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, scene));
}

void DoorLayer::onBack(CCObject*) {
    CCDirector::get()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
}

void DoorLayer::keyBackClicked() {
    this->onBack(nullptr);
}
