/****************************************************************************
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.
 
 http://www.cocos2d-x.org
 
 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:
 
 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.
 
 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/
#include "HelloWorldScene.h"
#include <algorithm>
#include <cmath>

using cocos2d::Color4F;
using cocos2d::Vec2;
using cocos2d::EventKeyboard;
using std::to_string;

namespace
{
const Color4F navy(0.06f, 0.12f, 0.20f, 1);
const Color4F panelColor(0.11f, 0.21f, 0.32f, 1);
const Color4F mint(0.18f, 0.81f, 0.64f, 1);
const Color4F orange(1, 0.56f, 0.20f, 1);
const Color4F red(0.95f, 0.25f, 0.18f, 1);

std::string food(IngredientType type)
{
    if (type == IngredientType::vegetable) return "菜";
    return type == IngredientType::meat ? "肉" : "土豆";
}

std::string itemName(const Ingredient* item)
{
    if (!item) return "空";
    if (item->getState() == IngredientState::burnt) return "烧焦";
    std::string prefix = item->getState() == IngredientState::raw ? "生" :
                         item->getState() == IngredientState::cooked ? "熟" : "已切";
    return prefix + food(item->getType());
}

std::string requirement(const IngredientRequirement& req)
{
    std::string method = req.state == IngredientState::chopped ? "切" :
        req.type == IngredientType::potato ? "切后加热" : "加热";
    return food(req.type) + "·" + method;
}

const char* stoveStatus(const CookingStation& stove, int secondsUntilBurn)
{
    const auto* item = stove.getIngredient();
    if (!item)
    {
        return "空炉";
    }
    if (item->getState() == IngredientState::burnt)
    {
        return "烧焦";
    }
    if (item->getState() == IngredientState::cooked)
    {
        return secondsUntilBurn <= 1 ? "将焦" : "可取出";
    }
    return "加热中";
}

const char* stationHint(char tile)
{
    switch (tile)
    {
        case 'I': return "取料台 · 1 蔬菜  2 肉  3 土豆";
        case 'C': return "切配台 · E 放入食材或取回";
        case 'J': return "右炉 · E 放入或取回";
        case 'H': return "加热台 · E 放入或取回，注意进度";
        case 'P': return "装盘台 · E 装盘，空手按 E 端盘";
        case 'O': return "出餐台 · 端着餐盘按 E 交付";
    }
    return "靠近工位后按提示操作";
}

char command(EventKeyboard::KeyCode code)
{
    using K = EventKeyboard::KeyCode;
    switch (code)
    {
        case K::KEY_W: return 'W';
        case K::KEY_A: return 'A';
        case K::KEY_S: return 'S';
        case K::KEY_D: return 'D';
        case K::KEY_E: return 'E';
        case K::KEY_P: return 'P';
        case K::KEY_Q: return 'Q';
        case K::KEY_R: return 'R';
        case K::KEY_M: return 'M';
        case K::KEY_1: return '1';
        case K::KEY_2: return '2';
        case K::KEY_3: return '3';
        default: return 0;
    }
}
}

cocos2d::Scene* HelloWorld::createScene() { return HelloWorld::create(); }

bool HelloWorld::init()
{
    if (!cocos2d::Scene::init()) return false;
    auto director = cocos2d::Director::getInstance();
    auto size = director->getVisibleSize();
    auto origin = director->getVisibleOrigin();
    float scale = (std::min)(size.width / 480.f, size.height / 320.f);
    panel = cocos2d::Node::create();
    panel->setScale(scale);
    panel->setPosition(origin.x + (size.width-480*scale)/2, origin.y + (size.height-320*scale)/2);
    addChild(panel);
    art = cocos2d::DrawNode::create();
    panel->addChild(art);
    auto listener = cocos2d::EventListenerKeyboard::create();
    listener->onKeyPressed = [this](EventKeyboard::KeyCode key, cocos2d::Event*) {
        char input = command(key);
        if (input)
        {
            game.handleKey(input);
            refresh();
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
    scheduleUpdate();
    refresh();
    return true;
}

void HelloWorld::update(float dt)
{
    if (game.getState() != GameState::playing)
    {
        return;
    }
    game.update(dt);

    const auto& stove = game.getKitchen().getStove();
    const auto& right = game.getKitchen().getSecondStove();
    const int progress = static_cast<int>(100 * stove.getProgress());
    const int seconds = static_cast<int>(std::ceil(game.getRemainingTime()));
    const int burnSeconds = static_cast<int>(std::ceil(stove.getTimeUntilBurn()));

    if (game.getState() != GameState::playing || progress != lastProgress ||
        static_cast<int>(100 * right.getProgress()) != lastRight ||
        static_cast<int>(std::ceil(right.getTimeUntilBurn())) != lastRightBurn ||
        seconds != lastSecond || burnSeconds != lastBurnSeconds)
    {
        refresh();
    }
}

void HelloWorld::label(const std::string& text, float x, float y, float size, float width)
{
    if (text.empty()) return;
    if (used == labels.size())
    {
        auto node = cocos2d::Label::createWithSystemFont(" ", "Microsoft YaHei", 24);
        panel->addChild(node, 1);
        labels.push_back(node);
    }
    auto node = labels[used++];
    node->setVisible(true);
    node->setString(text);
    node->setPosition(x, y);
    float w = node->getContentSize().width;
    node->setScale(w > 0 ? (std::min)(size/24.f, width/w) : size/24.f);
}

void HelloWorld::refresh()
{
    for (auto node : labels) node->setVisible(false);
    used = 0;
    art->clear();
    art->drawSolidRect(Vec2(0,0), Vec2(480,320), navy);
    auto state = game.getState();
    if (state == GameState::playing)
    {
        drawKitchen();
        return;
    }
    art->drawSolidRect(Vec2(42,48),Vec2(438,272),panelColor);
    art->drawSolidRect(Vec2(42,268),Vec2(438,272),mint);
    if (state == GameState::menu)
    {
        label("限时餐厅",240,210,32,360);
        label("TIME KITCHEN",240,171,16,360);
        label("按 E 选择关卡",240,113,18,350);
        label("WASD 移动    E 交互    Q 丢弃",240,78,13,360);
        label(game.getFeedback(), 240, 58, 11, 360);
    }
    else if (state == GameState::selectLevel)
    {
        label("选择厨房",240,225,24,350);
        label("1   街角小店    180 秒    目标 30 分",240,185,16,365);
        label("2   繁忙餐厅    150 秒    目标 50 分",240,149,16,365);
        label("3   双炉晚宴    140 秒    目标 80 分",240,113,16,365);
        label("按 1 / 2 / 3 选关     M 返回",240,72,14,355);
    }
    else if (state == GameState::paused)
    {
        label("已暂停",240,212,26,330);
        label("P 继续     R 重开     M 主菜单",240,156,17,360);
        label("靠近工位按 E 操作，取料用 1 / 2 / 3", 240, 107, 14, 370);
        label("加热 5 秒成熟，继续 3 秒烧焦",240,77,14,370);
    }
    else
    {
        const auto& orders = game.getOrders();
        label(orders.getScore() >= game.getTarget() ? "达标！" : "未达标",240,226,26,350);
        label("第 " + to_string(game.getLevel()) + " 关   得分 " + to_string(orders.getScore())
              + " / " + to_string(game.getTarget()),240,179,19,360);
        label("完成 " + to_string(orders.getCompletedCount()) + " 单    超时 " +
              to_string(orders.getExpiredCount()) + " 单",240,143,16,350);
        label(game.getFeedback(),240,110,12,370);
        label("R 重新开始     M 主菜单",240,73,15,360);
    }
}

void HelloWorld::drawKitchen()
{
    const auto& kitchen = game.getKitchen();
    const auto& player = kitchen.getPlayer();
    const auto& stove = kitchen.getStove();
    const auto& orders = game.getOrders();
    const auto& right = kitchen.getSecondStove();
    lastRight = static_cast<int>(100 * right.getProgress());
    lastRightBurn = static_cast<int>(std::ceil(right.getTimeUntilBurn()));
    lastSecond = static_cast<int>(std::ceil(game.getRemainingTime()));
    lastProgress = static_cast<int>(100 * stove.getProgress());
    lastBurnSeconds = static_cast<int>(std::ceil(stove.getTimeUntilBurn()));
    label("第 " + to_string(game.getLevel()) + " 关     剩余 " + to_string(lastSecond) +
          " 秒     得分 " + to_string(orders.getScore()) + " / " + to_string(game.getTarget()),
          143,300,15,265);
    label("当前订单  /  同菜按下单顺序",376,300,14,181);
    float top = 280;
    for (const auto& order : orders.getOrders())
    {
        const auto& recipe = order.getRecipe();
        float time = order.getRemainingTime();
        art->drawSolidRect(Vec2(284,top-46), Vec2(472,top),panelColor);
        art->drawSolidRect(Vec2(284,top-46), Vec2(287,top),time <= 10 ? red : mint);
        label(recipe.getName() + "   +" + to_string(order.getReward()) + " 分     " +
            to_string(static_cast<int>(std::ceil(time))) + " 秒",378,top-13,13,177);
        std::string detail;
        for (const auto& req : recipe.getRequirements())
        {
            if (!detail.empty()) detail += " + ";
            detail += requirement(req);
        }
        label(detail,378,top-33,12,177);
        top -= 50;
    }
    float wait = game.getNextOrderDelay();
    if (wait >= 0)
        label("下一单还有 " + to_string(static_cast<int>(std::ceil(wait))) + " 秒",378,top-20,13,177);
    const auto& map = game.getLayout();
    const StationTarget station = kitchen.findAdjacentStation(map);

    for (int r = 0; r < static_cast<int>(map.size()); ++r)
    {
        for (int c = 0; c < static_cast<int>(map[r].size()); ++c)
        {
            char cell = map[r][c];
            float x = 28 + c*38.f, y = 264 - r*33.f;
            bool floor = cell == '.' || cell == 'S';
            Color4F color = cell == '#' ? panelColor : floor ?
                Color4F(0.29f,0.41f,0.50f,1) : Color4F(0.57f,0.30f,0.12f,1);
            art->drawSolidRect(Vec2(x-18,y-15),Vec2(x+18,y+15),color);
            if (cell == '#' || floor) continue;
            std::string title, status;
            if (cell == 'I')
            {
                title = "取料";
                status = "1 2 3";
            }
            if (cell == 'C')
            {
                title = "切配";
                status = itemName(kitchen.getBoard().getIngredient());
            }
            const auto& burner = cell == 'J' ? right : stove;
            if (cell == 'H' || cell == 'J')
            {
                title = game.getLevel() == 3 ? (cell == 'J' ? "右炉" : "左炉") : "加热";
                status = stoveStatus(burner, cell == 'J' ? lastRightBurn : lastBurnSeconds);
            }
            if (cell == 'P')
            {
                title = "装盘";
                status = player.getPlate() ? "无盘" : to_string(kitchen.getPlate().getIngredientCount())+" 份";
            }
            if (cell == 'O')
            {
                title = "出餐";
                status = "E";
            }
            label(title,x,y+7,11,34);
            label(status,x,y-6,10,34);
            if ((cell == 'H' || cell == 'J') && burner.getIngredient())
                art->drawSolidRect(Vec2(x-18,y-15),Vec2(x-18+36.f*burner.getProgress(),y-12),
                    burner.getIngredient()->getState() == IngredientState::cooked ? orange : mint);
            if (station.row == r && station.col == c)
            {
                art->drawSolidRect(Vec2(x-18,y+15),Vec2(x+18,y+17),mint);
            }
        }
    }
    float px = 28+38.f*player.getCol(), py = 264-33.f*player.getRow();
    art->drawSolidCircle(Vec2(px,py-3),10,0,24,mint);
    art->drawSolidCircle(Vec2(px,py+2),7,0,24,Color4F(1,0.78f,0.50f,1));
    for (int n = -1; n <= 1; ++n)
        art->drawSolidCircle(Vec2(px+5*n,py+9),4,0,16,Color4F(1,1,1,1));
    for (int n : {-1,1}) art->drawSolidCircle(Vec2(px+3*n,py+2),1,0,8,navy);
    std::string hand = player.getPlate() ? "餐盘" : itemName(player.getIngredient());
    const auto& items = kitchen.getPlate().getIngredients();
    std::string tray;
    for (std::size_t i = 0; i < items.size() && i < 3; ++i)
        tray += " " + itemName(items[i].get());
    if (items.size() > 3) tray += " 等" + to_string(items.size()) + "份";
    auto heat = [](const CookingStation& unit, int progress, int burn) {
        std::string text = itemName(unit.getIngredient());
        if (unit.getIsHeating())
        {
            if (unit.getIngredient()->getState() == IngredientState::cooked)
                text += " " + to_string(burn) + "秒后焦";
            else text += " " + to_string(progress) + "%";
        }
        return text;
    };
    std::string heatText = heat(stove, lastProgress, lastBurnSeconds);
    if (game.getLevel() == 3)
        heatText = "左炉 " + heatText + "    右炉 " + heat(right, lastRight, lastRightBurn);
    else heatText = "加热 " + heatText;
    label(heatText,141,265,12,251);
    label(game.getGuide(),141,99,11,252);
    label("手持 " + hand + "    盘中" + (tray.empty() ? " 空" : tray),240,63,13,464);
    label(game.getFeedback(), 240, 79, 11, 462);
    label(stationHint(station.tile), 240, 40, 13, 462);
    label("WASD 移动    E 操作    Q 丢弃    P 暂停    R 重开    M 菜单",240,15,12,465);
}
