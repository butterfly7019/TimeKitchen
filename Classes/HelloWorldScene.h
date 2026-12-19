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
#pragma once
#include "cocos2d.h"
#include "GameManager.h"
#include <map>
#include <set>

class HelloWorld : public cocos2d::Scene
{
public:
    static cocos2d::Scene* createScene();
    bool init() override;
    void update(float dt) override;
    CREATE_FUNC(HelloWorld);

private:
    GameManager game;
    bool showingHelp = false;
    float noticeTime = 0;
    std::string notice;
    void drawHelp();
    void drawOrders();
    void drawPlayerCard(const Player& owner, bool second, float left, float width,
                        const std::string& held, const std::string& hint);
    void showFeedback();
    bool muted=false;
    float phase=0, frameTime=0, popup=0;
    float slide[2]={}, shiftX[2]={}, shiftY[2]={};
    int gained=0;
    void sound(const std::string& cue);
    cocos2d::Node* panel = nullptr;
    cocos2d::DrawNode* art = nullptr;
    std::vector<cocos2d::Label*> labels;
    std::size_t used = 0;
    int lastSecond = -1;
    int lastProgress = -1;
    int lastBurnSeconds = -1;
    int lastRight = -1;
    int lastRightBurn = -1;
    struct Batch
    {
        std::vector<cocos2d::Sprite*> sprites;
        std::size_t count = 0;
    };
    std::map<std::string, Batch> batches;
    std::set<std::string> missing;
    cocos2d::DrawNode* marks = nullptr;
    std::string facing[2] = {"front","front"};
    bool icon(const std::string& name, float x, float y, float w, float h, int z, int tile = -1);
    void refresh();
    void drawKitchen();
    void label(const std::string& text, float x, float y, float size, float width,
               cocos2d::Color3B color = cocos2d::Color3B::WHITE);
};
