#include "DoorLayer.hpp"
#include "Achievements.hpp"
#include "CoinInject.hpp"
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
        std::string encoded = data.substr(start, end - start);
        std::string value;
        value.reserve(encoded.size());
        for (size_t pos = 0; pos < encoded.size();) {
            if (encoded.compare(pos, 5, "&amp;") == 0) {
                value += '&'; pos += 5;
            } else if (encoded.compare(pos, 4, "&lt;") == 0) {
                value += '<'; pos += 4;
            } else if (encoded.compare(pos, 4, "&gt;") == 0) {
                value += '>'; pos += 4;
            } else if (encoded.compare(pos, 6, "&quot;") == 0) {
                value += '"'; pos += 6;
            } else if (encoded.compare(pos, 6, "&apos;") == 0) {
                value += '\''; pos += 6;
            } else {
                value += encoded[pos++];
            }
        }
        return value;
    }

    int gmdInt(std::string const& data, std::string const& key) {
        auto marker = "<k>" + key + "</k><i>";
        auto start = data.find(marker);
        if (start == std::string::npos) return 0;
        start += marker.size();
        auto end = data.find("</i>", start);
        if (end == std::string::npos) return 0;
        return std::atoi(data.substr(start, end - start).c_str());
    }

    std::vector<std::filesystem::path> listLevels(std::string const& section) {
        std::vector<std::filesystem::path> out;
        std::error_code ec;
        std::filesystem::path dir((Mod::get()->getResourcesDir() / section).string());
        if (!std::filesystem::exists(dir, ec)) return out;
        std::filesystem::directory_iterator end;
        for (std::filesystem::directory_iterator it(dir, ec); !ec && it != end; it.increment(ec)) {
            if (!ec && it->path().extension() == ".gmd") out.push_back(it->path());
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
    if (!backSpr) backSpr = ButtonSprite::create("Back", 50, true, "goldFont.fnt", "GJ_button_01.png", 25.f, 0.6f);
    auto backBtn = CCMenuItemSpriteExtra::create(backSpr, this, menu_selector(DoorLayer::onBack));
    backBtn->setPosition({25, win.height - 25});
    backMenu->addChild(backBtn);
    this->addChild(backMenu);

    // Section buttons
    auto secMenu = CCMenu::create();
    secMenu->setPosition({win.width / 2, win.height - 60});
    char const* names[4] = {"Full Version", "More Coins", "Official +5", "Achievements"};
    for (int i = 0; i < 4; i++) {
        auto spr = ButtonSprite::create(names[i], 95, true, "goldFont.fnt", "GJ_button_01.png", 30.f, 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(DoorLayer::onSection));
        btn->setTag(i);
        secMenu->addChild(btn);
    }
    secMenu->alignItemsHorizontallyWithPadding(8.f);
    this->addChild(secMenu);

    achUnlock("knock");

    m_listRoot = CCNode::create();
    this->addChild(m_listRoot);
    this->refreshList();

    this->setKeypadEnabled(true);
    return true;
}

void DoorLayer::refreshList() {
    m_listRoot->removeAllChildren();
    auto win = CCDirector::get()->getWinSize();

    if (m_section == "ach") {
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_listRoot->addChild(menu);

        float y = win.height - 105;

        // "No cube" row
        {
            auto lbl = CCLabelBMFont::create("Default cube", "bigFont.fnt");
            lbl->limitLabelWidth(200.f, 0.5f, 0.2f);
            lbl->setAnchorPoint({0, 0.5f});
            lbl->setPosition({win.width / 2 - 100, y});
            m_listRoot->addChild(lbl);
            bool on = equippedCube().empty();
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(on ? "Equipped" : "Equip", 70, true, "goldFont.fnt", "GJ_button_01.png", 25.f, 0.5f),
                this, menu_selector(DoorLayer::onEquip));
            btn->setTag(-1);
            btn->setEnabled(!on);
            btn->setPosition({win.width / 2 + 120, y});
            menu->addChild(btn);
            y -= 38.f;
        }

        int idx = 0;
        for (auto const& a : ACHIEVEMENTS) {
            bool unlocked = achUnlocked(a.id);

            auto icon = CCSprite::create((Mod::get()->getResourcesDir() / "cubes" / (std::string(a.cube) + ".png")).string().c_str());
            if (icon) {
                icon->setScale(28.f / icon->getContentWidth());
                icon->setPosition({win.width / 2 - 125, y});
                if (!unlocked) icon->setColor({40, 40, 40});
                m_listRoot->addChild(icon);
            }

            auto title = CCLabelBMFont::create(a.name, "goldFont.fnt");
            title->setScale(0.55f);
            title->setAnchorPoint({0, 0.5f});
            title->setPosition({win.width / 2 - 100, y + 8});
            m_listRoot->addChild(title);

            auto desc = CCLabelBMFont::create(a.description, "chatFont.fnt");
            desc->setScale(0.6f);
            desc->setAnchorPoint({0, 0.5f});
            desc->setPosition({win.width / 2 - 100, y - 8});
            m_listRoot->addChild(desc);

            bool on = unlocked && equippedCube() == a.cube;
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(!unlocked ? "Locked" : (on ? "Equipped" : "Equip"), 70, true, "goldFont.fnt",
                                     unlocked ? "GJ_button_01.png" : "GJ_button_04.png", 25.f, 0.5f),
                this, menu_selector(DoorLayer::onEquip));
            btn->setTag(idx);
            btn->setEnabled(unlocked && !on);
            btn->setPosition({win.width / 2 + 120, y});
            menu->addChild(btn);

            y -= 38.f;
            idx++;
        }
        return;
    }

    if (m_section == "official") {
        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        m_listRoot->addChild(menu);
        float y = win.height - 105;
        int idx = 0;
        for (auto const& e : officialEntries()) {
            auto lbl = CCLabelBMFont::create((std::string(e.name) + " (+5 coins)").c_str(), "bigFont.fnt");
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
        }
        return;
    }

    auto files = listLevels(m_section);
    if (files.empty()) {
        auto lbl = CCLabelBMFont::create("", "bigFont.fnt");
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
    int tag = sender->getTag();
    m_section = tag == 0 ? "full" : (tag == 1 ? "coins" : (tag == 2 ? "official" : "ach"));
    this->refreshList();
}

void DoorLayer::onEquip(CCObject* sender) {
    int idx = sender->getTag();
    if (idx < 0) {
        setEquippedCube("");
    } else if (idx < (int)ACHIEVEMENTS.size() && achUnlocked(ACHIEVEMENTS[idx].id)) {
        setEquippedCube(ACHIEVEMENTS[idx].cube);
    }
    this->refreshList();
}

void DoorLayer::onPlay(CCObject* sender) {
    if (m_section == "official") {
        int i = sender->getTag();
        auto const& entries = officialEntries();
        if (i < 0 || i >= (int)entries.size()) return;
        auto src = LevelTools::getLevel(entries[i].levelID, false);
        if (!src || src->m_levelString.empty()) {
            FLAlertLayer::create("Error", "Could not read this official level.", "OK")->show();
            return;
        }
        std::string raw = ZipUtils::decompressString(src->m_levelString, false, 0);
        std::string withCoins = coininject::addCoins(raw, entries[i].cubeRanges);
        if (withCoins == raw) {
            FLAlertLayer::create("Notice", "Not enough safe spots found, playing the original.", "OK")->show();
        }
        auto level = GJGameLevel::create();
        level->m_levelName = std::string(entries[i].name) + " +5 Coins";
        level->m_levelString = ZipUtils::compressString(withCoins, false, 0, 0);
        level->m_levelType = GJLevelType::Default;
        level->m_levelID = 0;
        g_doorSection = "coins";
        auto scene = PlayLayer::scene(level, false);
        CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, scene));
        return;
    }

    auto files = listLevels(m_section);
    int idx = sender->getTag();
    if (idx < 0 || idx >= (int)files.size()) return;

    std::ifstream in(files[idx], std::ios::binary);
    if (!in.is_open()) {
        FLAlertLayer::create("Error", "Could not open this level file.", "OK")->show();
        return;
    }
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
    level->m_levelType = GJLevelType::Default;
    level->m_levelID = 0;

    // Custom song (full song) if the file names one; otherwise the default track.
    if (int song = gmdInt(data, "k45")) level->m_songID = song;
    if (int track = gmdInt(data, "k8")) level->m_audioTrack = track;

    g_doorSection = m_section;
    auto scene = PlayLayer::scene(level, false);
    CCDirector::get()->pushScene(CCTransitionFade::create(0.5f, scene));
}

void DoorLayer::onBack(CCObject*) {
    CCDirector::get()->popSceneWithTransition(0.5f, PopTransition::kPopTransitionFade);
}

void DoorLayer::keyBackClicked() {
    this->onBack(nullptr);
}
