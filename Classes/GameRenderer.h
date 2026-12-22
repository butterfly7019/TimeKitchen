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
#include "GameAudio.h"
#include <map>
#include <set>

struct SceneEffects
{
    static constexpr float slideDuration = 0.105f;
    static constexpr float popupDuration = 0.85f;
    bool showingHelp = false;
    float noticeTime = 0;
    std::string notice;
    float phase = 0, popup = 0;
    float slide[2] = {}, shiftX[2] = {}, shiftY[2] = {};
    int gained = 0;
    std::string facing[2] = {"front", "front"};
};

class GameRenderer
{
  public:
    GameRenderer(const GameManager& game, const SceneEffects& effects, const GameAudio& audio)
        : game(game), effects(effects), audio(audio)
    {
    }
    void attach(cocos2d::Scene& scene);
    void refresh();

  private:
    static std::string foodArt(const Ingredient* item);
    static std::string trayArt(const Plate& tray);

    const GameManager& game;
    const SceneEffects& effects;
    const GameAudio& audio;
    void drawHelp();
    void drawOrders();
    void drawTutorial();
    void drawResult();
    void star(float x, float y, float radius, bool earned);
    void box(float x, float y, float w, float h, float r, cocos2d::Color4F fill);
    void drawPlayerCard(const Player& owner, bool second, float left, float width, const std::string& held,
                        const std::string& hint);
    // 节点由场景树持有，缓存仅用于复用。
    cocos2d::Node* panel = nullptr;
    cocos2d::DrawNode* art = nullptr;
    std::vector<cocos2d::Label*> labels;
    std::size_t used = 0;
    struct Batch
    {
        std::vector<cocos2d::Sprite*> sprites;
        std::size_t count = 0;
    };
    std::map<std::string, Batch> batches;
    std::set<std::string> missing;
    cocos2d::DrawNode* marks = nullptr;
    bool icon(const std::string& name, float x, float y, float w, float h, int z, int tile = -1);
    void drawKitchen();
    void label(const std::string& text, float x, float y, float size, float width,
               cocos2d::Color3B color = cocos2d::Color3B::WHITE);
};
