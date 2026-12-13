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
#include "SimpleAudioEngine.h"
#include <algorithm>
#include <string>
#include <cmath>
USING_NS_CC;

const std::array<HelloWorld::Dish, HelloWorld::kOrderCount> HelloWorld::kTestOrders = {{
    Dish::TomatoSalad,
    Dish::VegetableSoup,
    Dish::FriedEgg
}};

Scene* HelloWorld::createScene()
{
    return HelloWorld::create();
}

// Print useful error message instead of segfaulting when files are not there.
static void problemLoading(const char* filename)
{
    printf("Error while loading: %s\n", filename);
    printf("Depending on how you compiled you might have to add 'Resources/' in front of filenames in HelloWorldScene.cpp\n");
}

// on "init" you need to initialize your instance
bool HelloWorld::init()
{
    if (!Scene::init())
    {
        return false;
    }

    const int rows = 6;
    const int cols = 7;
    const char layout[rows][cols + 1] = {
        "#######",
        "#ICHPO#",
        "#.....#",
        "#..S..#",
        "#.....#",
        "#######"
    };

    const auto size = Director::getInstance()->getVisibleSize();
    const auto origin = Director::getInstance()->getVisibleOrigin();
    const float tile = 0.88f * (std::min)(size.width / cols, size.height / rows);
    const float left = origin.x + (size.width - cols * tile) / 2.0f;
    const float bottom = origin.y + (size.height - rows * tile) / 2.0f;
    const float gap = tile * 0.025f;

    auto drawing = DrawNode::create();
    addChild(drawing);

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            const char cell = layout[row][col];
            const bool isWall = cell == '#';
            const bool isFloor = cell == '.' || cell == 'S';

            const float x = left + col * tile;
            // 网格行号向下增加，Cocos2d-x 的 Y 坐标向上增加。
            const float y = bottom + (rows - 1 - row) * tile;
            const Vec2 center(x + tile / 2.0f, y + tile / 2.0f);

            Color4F color(0.97f, 0.78f, 0.49f, 1.0f);
            if (isWall)
            {
                color = Color4F(0.27f, 0.33f, 0.39f, 1.0f);
            }
            else if (isFloor)
            {
                color = Color4F(0.91f, 0.93f, 0.94f, 1.0f);
            }

            drawing->drawSolidRect(
                Vec2(x + gap, y + gap),
                Vec2(x + tile - gap, y + tile - gap),
                color);

            if (cell == 'S')
            {
                drawing->drawSolidCircle(
                    center, tile * 0.22f, 0.0f, 24,
                    Color4F(0.17f, 0.58f, 0.38f, 1.0f));
            }
            else if (!isWall && !isFloor)
            {
                auto label = Label::createWithSystemFont(
                    std::string(1, cell), "Arial", tile * 0.33f);
                label->setTextColor(Color4B(51, 37, 20, 255));
                label->setPosition(center);
                addChild(label, 1);
            }
        }
    }

    scoreLabel_ = Label::createWithSystemFont("分数：" + std::to_string(score_), "Microsoft YaHei", 14);
    scoreLabel_->setAnchorPoint(Vec2(1.0f, 0.5f));
    scoreLabel_->setPosition(Vec2(origin.x + size.width - 12.0f, origin.y + size.height - 10.0f));
    addChild(scoreLabel_, 1);

    orderLabel_ = Label::createWithSystemFont("", "Microsoft YaHei", 14);
    orderLabel_->setAnchorPoint(Vec2(0.0f, 0.5f));
    orderLabel_->setPosition(Vec2(origin.x + 12.0f, origin.y + size.height - 10.0f));
    addChild(orderLabel_, 1);
    refreshOrderLabel();

    auto deliveryMenu = Menu::create();
    const Dish availableDishes[] = {Dish::TomatoSalad, Dish::VegetableSoup, Dish::FriedEgg};
    for (Dish dish : availableDishes)
    {
        auto deliveryText = Label::createWithSystemFont(
            std::string("交付") + dishName(dish), "Microsoft YaHei", 14);
        auto deliveryButton = MenuItemLabel::create(deliveryText, [this, dish](Ref*) {
            submitDish(dish);
        });
        deliveryMenu->addChild(deliveryButton);
    }

    deliveryMenu->alignItemsHorizontallyWithPadding(20.0f);
    deliveryMenu->setPosition(Vec2(origin.x + size.width / 2.0f, origin.y + 10.0f));
    addChild(deliveryMenu, 2);

    scheduleUpdate();

    return true;
}

const char* HelloWorld::dishName(Dish dish)
{
    switch (dish)
    {
    case Dish::TomatoSalad:
        return "番茄沙拉";
    case Dish::VegetableSoup:
        return "蔬菜汤";
    case Dish::FriedEgg:
        return "煎蛋";
    }

    return "未知菜品";
}

void HelloWorld::update(float dt)
{
    if (orderState_ != OrderState::Active)
    {
        return;
    }

    orderRemainingSeconds_ = (std::max)(0.0f, orderRemainingSeconds_ - dt);

    if (orderRemainingSeconds_ <= 0.0f)
    {
        orderState_ = OrderState::Expired;
        orderLabel_->setString("订单超时");
        scheduleNextOrder();
        return;
    }

    refreshOrderLabel();
}

void HelloWorld::submitDish(Dish dish)
{
    if (orderState_ != OrderState::Active)
    {
        return;
    }

    if (dish != kTestOrders[currentOrderIndex_])
    {
        dishMismatch_ = true;
        refreshOrderLabel();
        return;
    }

    constexpr int kTestOrderPoints = 10;
    // 切换为已交付状态，保证同一张订单只结算一次。
    orderState_ = OrderState::Delivered;
    score_ += kTestOrderPoints;

    orderLabel_->setString("订单已交付");
    scoreLabel_->setString("分数：" + std::to_string(score_));
    scheduleNextOrder();
}

void HelloWorld::refreshOrderLabel()
{
    const int seconds = static_cast<int>(std::ceil(orderRemainingSeconds_));
    orderLabel_->setString(
        "第 " + std::to_string(currentOrderIndex_ + 1) + "/" +
        std::to_string(kTestOrders.size()) + " 单：" + dishName(kTestOrders[currentOrderIndex_]) +
        "  剩余 " + std::to_string(seconds) + " 秒" +
        (dishMismatch_ ? "  菜品不匹配" : ""));
}

void HelloWorld::scheduleNextOrder()
{
    scheduleOnce([this](float) {
        if (currentOrderIndex_ + 1 == kTestOrders.size())
        {
            orderLabel_->setString("本轮结束");
            return;
        }

        ++currentOrderIndex_;
        orderRemainingSeconds_ = kOrderDurationSeconds;
        orderState_ = OrderState::Active;
        dishMismatch_ = false;
        refreshOrderLabel();
    }, 1.0f, "next_test_order");
}

void HelloWorld::menuCloseCallback(Ref* pSender)
{
    //Close the cocos2d-x game scene and quit the application
    Director::getInstance()->end();

    #if (CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
    exit(0);
#endif

    /*To navigate back to native iOS screen(if present) without quitting the application  ,do not use Director::getInstance()->end() and exit(0) as given above,instead trigger a custom event created in RootViewController.mm as below*/

    //EventCustom customEndEvent("game_scene_close_event");
    //_eventDispatcher->dispatchEvent(&customEndEvent);


}
