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

#ifndef __HELLOWORLD_SCENE_H__
#define __HELLOWORLD_SCENE_H__

#include "cocos2d.h"

#include <array>
#include <cstddef>

class HelloWorld : public cocos2d::Scene
{
public:
    static cocos2d::Scene* createScene();

    virtual bool init();

    void update(float dt) override;
    
    // a selector callback
    void menuCloseCallback(cocos2d::Ref* pSender);
    
    // implement the "static create()" method manually
    CREATE_FUNC(HelloWorld);

private:
    enum class OrderState
    {
        Active,     // 进行中
        Delivered,  // 已交付
        Expired     // 已超时
    };

    enum class Dish
    {
        TomatoSalad,
        VegetableSoup,
        FriedEgg
    };

    static const char* dishName(Dish dish);
    void submitDish(Dish dish);
    void refreshOrderLabel();
    void scheduleNextOrder();

    static constexpr std::size_t kOrderCount = 3;
    static constexpr float kOrderDurationSeconds = 20.0f;
    static const std::array<Dish, kOrderCount> kTestOrders;

    std::size_t currentOrderIndex_ = 0;
    OrderState orderState_ = OrderState::Active;
    float orderRemainingSeconds_ = kOrderDurationSeconds;
    int score_ = 0;
    bool dishMismatch_ = false;
    cocos2d::Label* orderLabel_ = nullptr;
    cocos2d::Label* scoreLabel_ = nullptr;
};

#endif // __HELLOWORLD_SCENE_H__
