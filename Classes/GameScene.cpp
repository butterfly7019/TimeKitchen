/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.

 http://www.cocos2d-x.org

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright effects.notice and this permission effects.notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/
#include "GameScene.h"
#include "InputController.h"
#include "base/CCUserDefault.h"
#include "tinyxml2/tinyxml2.h"
#include <algorithm>
#include <tuple>

namespace
{
constexpr const char* layoutKeys[] = {"TimeKitchen.layout.v3", "TimeKitchen.layout.v2", "TimeKitchen.layout.v1"};

std::string portableLayout()
{
    return cocos2d::FileUtils::getInstance()->getDefaultResourceRootPath() + "TimeKitchen.layout";
}

bool saveLayout(const std::string& data)
{
    auto* files = cocos2d::FileUtils::getInstance();
    const auto path = portableLayout();
    // 已使用便携存档时继续写入同一位置，避免两份布局互相覆盖。
    if (!files->isFileExist(path))
    {
        if (auto* storage = cocos2d::UserDefault::getInstance())
        {
            storage->setStringForKey(layoutKeys[0], data);
            storage->flush();
            if (storage->getStringForKey(layoutKeys[0], "") == data) return true;
        }
    }
    return files->writeStringToFile(data, path) && files->getStringFromFile(path) == data;
}

void loadLayout(GameManager& game)
{
    auto* files = cocos2d::FileUtils::getInstance();
    const auto path = portableLayout();
    if (files->isFileExist(path) && game.loadMap(files->getStringFromFile(path))) return;
    const auto directory = files->getWritablePath();
    if (!directory.empty() && !files->isDirectoryExist(directory))
        files->createDirectory(directory);
    if (auto* defaults = cocos2d::UserDefault::getInstance())
    {
        for (auto key : layoutKeys)
            if (game.loadMap(defaults->getStringForKey(key, ""))) return;
    }

#if (CC_TARGET_PLATFORM == CC_PLATFORM_WIN32)
    // Windows 版引擎以程序名划分存档目录。只读取旧版的厨房布局，保留原文件。
    const std::string suffix = "/TimeKitchen/";
    if (directory.size() < suffix.size() ||
        directory.compare(directory.size() - suffix.size(), suffix.size(), suffix) != 0) return;
    const auto legacy = directory.substr(0, directory.size() - suffix.size()) + "/TemplateCpp/UserDefault.xml";
    if (!files->isFileExist(legacy)) return;
    tinyxml2::XMLDocument doc;
    if (doc.Parse(files->getStringFromFile(legacy).c_str()) != tinyxml2::XML_SUCCESS || !doc.RootElement())
        return;
    for (auto key : layoutKeys)
    {
        const auto* element = doc.RootElement()->FirstChildElement(key);
        if (element && element->GetText() && game.loadMap(element->GetText())) return;
    }
#endif
}

// 用操作前后的食材状态判断音效，不依赖贴图名称或食材对象的生命周期。
using ItemState = std::tuple<bool, IngredientType, IngredientState>;

ItemState itemState(const Ingredient* item)
{
    if (!item) return {};
    return {true, item->getType(), item->getState()};
}

auto handState(const Player* player)
{
    const Plate* plate = player ? player->getPlate() : nullptr;
    return std::make_tuple(itemState(player ? player->getIngredient() : nullptr), plate != nullptr,
                           plate ? plate->getIngredients().size() : 0);
}

auto hands(const PlayerInteraction& kitchen)
{
    return std::make_pair(handState(&kitchen.getPlayer()), handState(kitchen.getPartner()));
}

int heatingCount(const PlayerInteraction& kitchen)
{
    return static_cast<int>(kitchen.getStove().getIsHeating()) +
           static_cast<int>(kitchen.getSecondStove().getIsHeating());
}
}

cocos2d::Scene* GameScene::createScene()
{
    return GameScene::create();
}

bool GameScene::init()
{
    if (!cocos2d::Scene::init()) return false;
    renderer.attach(*this);
    loadLayout(game);
    auto listener = cocos2d::EventListenerKeyboard::create();
    listener->onKeyPressed = [this](cocos2d::EventKeyboard::KeyCode key, cocos2d::Event*) {
        handleInput(InputController::command(key));
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
    audio.play("music");
    scheduleUpdate();
    renderer.refresh();
    return true;
}

void GameScene::handleInput(char input)
{
    if (!input) return;
    if (input == 'U' && !game.inTutorial() && game.getState() != GameState::selectLevel) return;
    if (input == 'N')
    {
        audio.toggle();
        renderer.refresh();
        return;
    }
    // 帮助页复用暂停状态，冻结订单、炉灶和关卡计时。
    if (input == 'H')
    {
        if (effects.showingHelp || game.getState() == GameState::playing)
        {
            effects.showingHelp = !effects.showingHelp;
            game.handleKey('P');
            renderer.refresh();
        }
        return;
    }
    if (effects.showingHelp)
    {
        if (input != 'P' && input != 'R' && input != 'M') return;
        effects.showingHelp = false;
    }
    const bool saving = game.getState() == GameState::editor && (input == 'V' || input == 'Y');
    const auto before = game.getState();
    if (before == GameState::selectLevel && !game.isCoop())
    {
        if (input == '1' && !offeredTutorial) input = 'U';
        if (input == 'U') offeredTutorial = true;
    }
    const bool practicing = game.inTutorial();
    const bool active = before == GameState::playing && input != 'R';
    const int score = game.getOrders().getScore();
    const auto mover = std::string("WASDijkl").find(input);
    const int id = mover < 4 ? 0 : 1;
    auto actor = [&]() -> const Player* {
        return id ? game.getKitchen().getPartner() : &game.getKitchen().getPlayer();
    };
    int row = -1, col = -1;
    bool washing = false;
    int heating = 0;
    ItemState board{};
    decltype(hands(game.getKitchen())) held{};
    if (active)
    {
        if (mover != std::string::npos && actor())
        {
            row = actor()->getRow();
            col = actor()->getCol();
        }
        board = itemState(game.getKitchen().getBoard().getIngredient());
        held = hands(game.getKitchen());
        heating = heatingCount(game.getKitchen());
        washing = game.getKitchen().getPlates().getWasher().isBusy();
    }
    game.handleKey(input);
    if (practicing && !game.inTutorial() && game.getState() == GameState::playing)
    {
        effects = {};
        showFeedback();
        audio.play(input == 'E' ? "serve" : "tap");
        renderer.refresh();
        return;
    }
    if (input == 'R' || game.getState() != GameState::playing)
        effects.noticeTime = 0;
    else if (active)
        showFeedback();
    if (game.getState() == GameState::result && before != GameState::result)
        audio.play(game.getOrders().getScore() >= game.getTarget() ? "win" : "lose");
    else if (!active || game.getState() != GameState::playing)
    {
        if (before != game.getState() || input == 'B' || input == 'T' || input == 'R') audio.play("tap");
        if (input == 'R' || before == GameState::selectLevel || before == GameState::editor)
            effects.slide[0] = effects.slide[1] = effects.popup = 0;
    }
    else if (mover != std::string::npos)
    {
        if (row >= 0 && actor() && (actor()->getRow() != row || actor()->getCol() != col))
        {
            effects.shiftX[id] = float(col - actor()->getCol());
            effects.shiftY[id] = float(actor()->getRow() - row);
            effects.slide[id] = SceneEffects::slideDuration;
        }
    }
    else
    {
        const int points = game.getOrders().getScore() - score;
        if (points > 0)
        {
            effects.gained = points;
            effects.popup = SceneEffects::popupDuration;
            audio.play("serve");
        }
        else if (!washing && game.getKitchen().getPlates().getWasher().isBusy())
            audio.play("wash");
        else if (heatingCount(game.getKitchen()) > heating)
            audio.play("heat");
        else if (board != itemState(game.getKitchen().getBoard().getIngredient()) &&
                 game.getKitchen().getBoard().getIngredient())
            audio.play("chop");
        else if (held != hands(game.getKitchen()))
            audio.play("pick");
    }
    if (game.getState() == GameState::playing)
    {
        if (input == 'R' || before == GameState::selectLevel || before == GameState::editor)
            effects.facing[0] = effects.facing[1] = "front";

        const char* dir[] = {"back", "left", "front", "right"};
        if (mover != std::string::npos) effects.facing[id] = dir[mover % 4];
    }
    if (saving && game.hasPendingSave())
    {
        game.finishSave(saveLayout(game.serialize()));
        if (game.getState() == GameState::playing) showFeedback();
    }
    renderer.refresh();
}

void GameScene::update(float dt)
{
    const auto state = game.getState();
    if (state != GameState::playing && state != GameState::menu) return;
    effects.phase += dt;
    frameTime += dt;
    if (state == GameState::menu)
    {
        if (frameTime >= .05f)
        {
            frameTime = 0;
            renderer.refresh();
        }
        return;
    }
    for (auto& t : effects.slide)
        t = (std::max)(0.f, t - dt);
    effects.popup = (std::max)(0.f, effects.popup - dt);
    const auto& orders = game.getOrders();
    const auto count = orders.getOrders().size();
    const int expired = orders.getExpiredCount();
    const auto stage = [](const CookingStation& stove) {
        const auto item = stove.getIngredient();
        return item ? item->getState() : IngredientState::raw;
    };
    const auto& k = game.getKitchen();
    const auto previousLeft = stage(k.getStove()), previousRight = stage(k.getSecondStove());
    const auto leftTime = k.getStove().getTimeUntilBurn();
    const auto rightTime = k.getSecondStove().getTimeUntilBurn();
    float remaining = game.getRemainingTime();
    effects.noticeTime = (std::max)(0.f, effects.noticeTime - dt);
    const auto previousFeedback = game.getFeedback();
    game.update(dt);
    if (previousFeedback != game.getFeedback()) showFeedback();
    if (game.getState() == GameState::result)
    {
        audio.play(orders.getScore() >= game.getTarget() ? "win" : "lose");
        renderer.refresh();
        return;
    }
    const auto left = stage(k.getStove()), right = stage(k.getSecondStove());
    const auto changedTo = [&](IngredientState target) {
        return (left == target && previousLeft != target) || (right == target && previousRight != target);
    };
    const bool nearBurn = (left == IngredientState::cooked && leftTime > 2 && k.getStove().getTimeUntilBurn() <= 2) ||
                          (right == IngredientState::cooked && rightTime > 2 && k.getSecondStove().getTimeUntilBurn() <= 2);
    if (expired != orders.getExpiredCount() || changedTo(IngredientState::burnt) || nearBurn ||
        (remaining > 10 && game.getRemainingTime() <= 10))
        audio.play("late");
    else if (changedTo(IngredientState::cooked))
        audio.play("ready");
    else if (count < orders.getOrders().size())
        audio.play("order");
    if (frameTime >= 1.f / 30)
    {
        frameTime = 0;
        renderer.refresh();
    }
}

void GameScene::showFeedback()
{
    const auto& text = game.getFeedback();
    if (text.empty() || text.find("不可通行") != std::string::npos) return;
    effects.notice = InputController::controlHint(text);
    effects.noticeTime = 2.f;
}
