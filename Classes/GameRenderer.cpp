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
#include "GameRenderer.h"
#include "InputController.h"
#include <algorithm>
#include <cmath>

using cocos2d::Color3B;
using cocos2d::Color4F;
using cocos2d::Vec2;
using std::to_string;

namespace
{
const Color4F pine(.045f, .185f, .175f, .98f), gold(.99f, .74f, .32f, 1);
const Color4F sea(.085f, .32f, .30f, 1), clay(.77f, .265f, .115f, 1);
const Color3B subtle(176, 201, 220);
const Color3B amber(255, 202, 103);
const Color3B coral(255, 132, 120);
const Color3B sky(106, 198, 255);
const Color3B jade(98, 231, 193);
const Color4F subtleStar(.55f, .69f, .65f, 1);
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
    if (item->getState() == IngredientState::mashed) return "薯泥";
    if (item->getState() == IngredientState::burnt) return "烧焦";
    std::string prefix = item->getState() == IngredientState::raw      ? "生"
                         : item->getState() == IngredientState::cooked ? "熟"
                                                                       : "已切";
    return prefix + food(item->getType());
}

std::string requirement(const IngredientRequirement& req)
{
    if (req.state == IngredientState::mashed) return "土豆·切熟压泥";
    std::string method = req.state == IngredientState::chopped ? "切"
                         : req.type == IngredientType::potato  ? "切后加热"
                                                               : "加热";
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
        return secondsUntilBurn <= 2 ? "快取" : "可取出";
    }
    return "加热中";
}

const char* stationHint(char tile)
{
    switch (tile)
    {
    case 'W':
        return "洗碗台 · 按 E 清洗一个脏盘，可离开";
    case 'B':
        return "备餐台 · 空格放下食材，空手按空格取回";
    case 'X':
        return "压泥台 · 手持熟土豆按交互键";
    case 'I':
        return "取料台 · 1 蔬菜  2 肉  3 土豆";
    case 'C':
        return "切配台 · E 放入食材或取回";
    case 'J':
        return "右炉 · E 放入或取回";
    case 'H':
        return "加热台 · E 放入或取回，注意进度";
    case 'P':
        return "装盘台 · E 装盘，空手按 E 端盘";
    case 'O':
        return "出餐台 · 端着餐盘按 E 交付";
    }
    return "靠近工位后按提示操作";
}

std::string stationArt(char ch)
{
    switch (ch)
    {
    case 'B':
        return "prep_counter";
    case 'I':
        return "ingredient_source";
    case 'C':
        return "chopping_station";
    case 'J':
    case 'H':
        return "cooking_station";
    case 'W':
        return "washing_station";
    case 'P':
        return "plating_station";
    case 'O':
        return "delivery_station";
    case 'X':
        return "mash_station";
    }
    return "";
}

std::string dishArt(const std::string& name)
{
    if (name == "沙拉") return "salad";
    if (name == "肉排") return "steak";
    if (name == "拼盘") return "combo";
    if (name == "双烤餐") return "hot_duo";
    if (name == "土豆泥") return "mashed_potato";
    if (name == "肉排配薯泥") return "steak_mash";
    return "plate_clean";
}

}

std::string GameRenderer::foodArt(const Ingredient* item)
{
    if (!item) return "";
    const std::string name = item->getType() == IngredientType::meat        ? "meat"
                             : item->getType() == IngredientType::vegetable ? "vegetable"
                                                                            : "potato";
    switch (item->getState())
    {
    case IngredientState::raw:
        return name + "_raw";
    case IngredientState::chopped:
        return name + "_chopped";
    case IngredientState::cooked:
        return name + "_cooked";
    case IngredientState::burnt:
        return name + "_burnt";
    case IngredientState::mashed:
        return "potato_mashed";
    }
    return "";
}

std::string GameRenderer::trayArt(const Plate& tray)
{
    const auto& v = tray.getIngredients();
    if (v.size() == 1)
    {
        auto a = foodArt(v[0].get());
        if (a == "vegetable_chopped") return "salad";
        if (a == "meat_cooked") return "steak";
        if (a == "potato_mashed") return "mashed_potato";
    }
    if (v.size() == 2)
    {
        auto a = foodArt(v[0].get()), b = foodArt(v[1].get());
        if (b < a) std::swap(a, b);
        if (a == "meat_cooked" && b == "potato_mashed") return "steak_mash";
        if (a == "meat_cooked" && b == "potato_cooked") return "hot_duo";
        if (a == "potato_cooked" && b == "vegetable_chopped") return "combo";
    }
    return "plate_clean";
}

void GameRenderer::attach(cocos2d::Scene& scene)
{
    auto director = cocos2d::Director::getInstance();
    auto size = director->getVisibleSize();
    auto origin = director->getVisibleOrigin();
    float scale = (std::min)(size.width / 480.f, size.height / 320.f);
    panel = cocos2d::Node::create();
    panel->setScale(scale);
    panel->setPosition(origin.x + (size.width - 480 * scale) / 2, origin.y + (size.height - 320 * scale) / 2);
    scene.addChild(panel);
    art = cocos2d::DrawNode::create();
    panel->addChild(art);
    marks = cocos2d::DrawNode::create();
    panel->addChild(marks, 5);
}

void GameRenderer::label(const std::string& text, float x, float y, float size, float width, Color3B color)
{
    if (text.empty()) return;
    if (used == labels.size())
    {
        auto node = cocos2d::Label::createWithSystemFont(" ", "Microsoft YaHei", 40);
        if (!node) return;
        panel->addChild(node, 7);
        labels.push_back(node);
    }
    auto node = labels[used++];
    node->setVisible(true);
    node->setColor(color);
    node->setString(text);
    node->setPosition(x, y);
    float w = node->getContentSize().width;
    node->setScale(w > 0 ? (std::min)(size / 40.f, width / w) : size / 40.f);
}

// 以纹理、图集格和层级为键复用节点。资源缺失时交给文字绘制。
bool GameRenderer::icon(const std::string& name, float x, float y, float w, float h, int z, int tile)
{
    if (name.empty() || missing.count(name)) return false;
    auto& pool = batches[name + ":" + to_string(z) + ":" + to_string(tile)];
    if (pool.count == pool.sprites.size())
    {
        const auto file = name + ".png";
        if (!cocos2d::FileUtils::getInstance()->isFileExist(file))
        {
            missing.insert(name);
            return false;
        }
        auto sp = cocos2d::Sprite::create(file);
        if (!sp)
        {
            missing.insert(name);
            return false;
        }
        if (tile >= 0)
        {
            auto size = sp->getContentSize();
            float tw = size.width / 4, th = size.height / 4;
            sp->setTextureRect(cocos2d::Rect((tile % 4) * tw, (tile / 4) * th, tw, th));
        }
        pool.sprites.push_back(sp);
        panel->addChild(sp, z);
    }
    auto sp = pool.sprites[pool.count++];
    auto size = sp->getContentSize();
    if (size.width <= 0 || size.height <= 0) return false;
    sp->setScale(w / size.width, h / size.height);
    sp->setPosition(x, y);
    sp->setVisible(true);
    return true;
}

void GameRenderer::box(float x, float y, float w, float h, float r, Color4F fill)
{
    float l = x - w / 2, b = y - h / 2;
    art->drawSolidRect(Vec2(l + r, b), Vec2(l + w - r, b + h), fill);
    art->drawSolidRect(Vec2(l, b + r), Vec2(l + w, b + h - r), fill);
    for (float cx : {l + r, l + w - r})
        for (float cy : {b + r, b + h - r})
            art->drawSolidCircle(Vec2(cx, cy), r, 0, 20, fill);
}

void GameRenderer::refresh()
{
    for (auto node : labels)
        node->setVisible(false);
    used = 0;
    for (auto& entry : batches)
    {
        auto& pool = entry.second;
        for (std::size_t i = 0; i < pool.count; ++i)
            pool.sprites[i]->setVisible(false);
        pool.count = 0;
    }
    marks->clear();
    art->clear();
    auto state = game.getState();
    if (state == GameState::playing || state == GameState::editor ||
        !icon("kitchen_bg", 240, 160, 480, 320, -1))
        art->drawSolidRect(Vec2(0, 0), Vec2(480, 320), navy);
    if (effects.showingHelp)
    {
        drawHelp();
        return;
    }
    if (state == GameState::editor)
    {
        const auto& draft = game.getDraft();
        label("第四关  /  布局编辑    " + std::to_string(draft.rows()) + "×" + std::to_string(draft.cols()),
              240, 297, 19, 420);
        const float dx = 448.0f / draft.cols();
        const float dy = 198.0f / draft.rows();
        for (int r = 0; r < draft.rows(); ++r)
            for (int c = 0; c < draft.cols(); ++c)
            {
                const int index = draft.index(r, c);
                const float x = 16 + dx * (c + 0.5f);
                const float y = 278 - dy * (r + 0.5f);
                const float w = dx / 2 - 0.5f;
                const float h = dy / 2 - 0.5f;
                char ch = draft.tile(r, c);
                if (index == game.getCursor() || index == game.getAnchor())
                    art->drawSolidRect(Vec2(x - w, y - h), Vec2(x + w, y + h),
                                       index == game.getCursor() ? mint : orange);
                art->drawSolidRect(Vec2(x - w + 2, y - h + 2), Vec2(x + w - 2, y + h - 2),
                                   ch == '#'   ? navy
                                   : ch == '.' ? panelColor
                                               : Color4F(0.42f, 0.25f, 0.13f, 1));
                std::string symbols = "#.SICHPOXWB";
                const char* names[] = {"墙",   "·",    "出生", "取料", "切配", "加热",
                                       "装盘", "出餐", "压泥", "洗碗", "备餐"};
                label(names[symbols.find(ch)], x, y, (std::min)(13.f, dy - 6), dx - 6);
            }
        label(game.getFeedback().empty() ? "绿框为光标，橙框为待交换格" : game.getFeedback(), 240, 68, 13,
              455);
        label("WASD 移动  E 交换  Q 墙体  1 小图  2 中图  R 默认大图", 240, 42, 13, 455);
        label("V 保存    Y 保存并试玩    M 返回菜单", 240, 17, 13, 455);
        return;
    }
    if (state == GameState::playing)
    {
        drawKitchen();
        return;
    }
    box(240, 157, 398, 254, 17, navy);
    box(240, 161, 398, 254, 17, gold);
    box(240, 161, 394, 250, 16, pine);
    icon("decoration", 43, 48, 48, 48, 2);
    icon("decoration", 437, 48, 48, 48, 2);
    if (state != GameState::selectLevel || game.isCoop())
        label(audio.isMuted() ? "N   开启声音" : "N   静音", 240, 48, 10, 115);
    if (state == GameState::menu)
    {
        float bob = 2.3f * std::sin(effects.phase * 3);
        icon("player1_front", 116, 244 + bob, 65, 65, 2);
        icon("player2_front", 364, 244 - bob, 65, 65, 2);
        label("限时餐厅", 240, 251, 27, 178);
        label("T I M E   K I T C H E N", 240, 226, 10, 166);
        box(155, 194, 162, 29, 8, sea);
        box(325, 194, 162, 29, 8, sea);
        label(game.isCoop() ? "B    双人协作" : "B    单人模式", 155, 194, 14, 150);
        label(game.hasCombo() ? "T   连单开启 · 20 秒" : "T    连单关闭", 325, 194, 13, 151);
        box(155, 150, 164, 41, 11, gold);
        box(155, 150, 161, 38, 10, clay);
        box(325, 150, 162, 39, 10, Color4F(.1f, .42f, .37f, 1));
        label("E   选择关卡", 155, 150, 17, 147);
        label("L   关卡编辑器", 325, 150, 15, 148);
        box(240, 93, 352, 58, 9, navy);
        for (int i = 0; i < 2; ++i)
        {
            float y = 105 - 24 * i;
            box(89, y, 31, 18, 5, i ? clay : Color4F(.14f, .38f, .69f, 1));
            label(i ? "P2" : "P1", 89, y, 11, 25);
            label(i ? "方向键移动   右Shift 操作   / 丢弃   回车存取   789 取料"
                    : "WASD 移动   E 操作   Q 丢弃   空格存取   123 取料",
                  258, y, 11, 293);
        }
    }
    else if (state == GameState::selectLevel)
    {
        label(game.isCoop() ? "双人厨房  ·  选择关卡" : "单人厨房  ·  选择关卡", 240, 263, 18, 326);
        const char* dishes[] = {"salad", "steak", "hot_duo", "steak_mash"};
        for (int i = 0; i < 4; ++i)
        {
            auto info = game.levelSummary(i + 1);
            float x = 151 + 178 * (i % 2), y = 209 - 83 * (i / 2);
            box(x, y, 170, 75, 10, sea);
            box(x - 61, y + 19, 28, 22, 6, clay);
            label(to_string(i + 1), x - 61, y + 19, 14, 22);
            icon(dishes[i], x - 58, y - 13, 44, 42, 2);
            label(info.custom ? "自定义厨房" : info.name, x + 21, y + 19, 15, 112);
            label(to_string(info.rows) + "×" + to_string(info.cols) + "   /   " + to_string(info.seconds) +
                      " 秒",
                  x + 21, y - 2, 11, 110);
            label("目标  " + to_string(info.target) + " 分", x + 21, y - 21, 12, 110);
        }
        if (!game.isCoop()) label("U   练习制作沙拉（不计时）", 240, 48, 10, 220, amber);
        label(game.levelSummary(4).custom ? "1–3  常规关卡     4  自定义     5  默认第四关     M  返回"
                                          : "数字键 1–4  进入关卡      M  返回",
              240, 69, 11, 344);
    }
    else if (state == GameState::paused)
    {
        label("已暂停", 240, 212, 26, 330);
        label("P 继续     R 重开     M 主菜单", 240, 156, 17, 360);
        if (game.getLayout().hasCounters())
        {
            label("备餐台：持食材放下，空手取回    P1 空格   P2 回车", 240, 132, 13, 370);
        }
        if (game.getLevel() != 1)
        {
            label("加急：前半程 +10    VIP：每过 1/4 时限由 +15 降 5 分", 240, 181, 12, 370);
        }
        label("P1  E 操作 Q 丢弃    P2  右Shift 操作 / 丢弃", 240, 107, 14, 370);
        label("加热 5 秒成熟，继续 3 秒烧焦", 240, 77, 14, 370);
    }
    else
    {
        drawResult();
    }
}

void GameRenderer::star(float x, float y, float radius, bool earned)
{
    // 从中心分三角形填充，避免凹多边形在不同显卡上的填充差异。
    const auto layer = [&](float size, float offset, Color4F color) {
        Vec2 points[10];
        const Vec2 center(x, y + offset);
        for (int i = 0; i < 10; ++i)
        {
            const float angle = i * 0.62831853f;
            const float r = i % 2 ? size * .49f : size;
            points[i] = center + Vec2(std::sin(angle) * r, std::cos(angle) * r);
        }
        for (int i = 0; i < 10; ++i)
            art->drawTriangle(center, points[i], points[(i + 1) % 10], color);
    };
    layer(radius, earned ? -1.f : 0.f, earned ? clay : subtleStar);
    layer(radius * (earned ? .89f : .75f), 0, earned ? gold : sea);
}

void GameRenderer::drawResult()
{
    const auto& orders = game.getOrders();
    const auto& stats = game.getStatistics();
    const int score = orders.getScore();
    const int target = game.getTarget();
    const int stars = GameStatistics::rating(score, target);
    const auto name =
        game.isCustomLevel() ? std::string("自定义厨房") : game.levelSummary(game.getLevel()).name;

    label("第 " + to_string(game.getLevel()) + " 关   " + name + "   /   " +
              (stars ? "挑战成功" : "未达目标"),
          240, 269, 15, 295, stars ? jade : coral);
    icon("player1_front", 103, 234, 53, 53, 2);
    icon(game.isCoop() ? "player2_front" : "delivery_station", 377, 234, 53, 53, 2);
    for (int i = 0; i < 3; ++i)
        star(240 + (i - 1) * 41, i == 1 ? 241 : 237, i == 1 ? 19 : 16, i < stars);
    label(to_string(score) + " 分", 240, 206, 23, 158, amber);
    label(stars == 3 ? "三星达成"
                     : "还差 " + to_string(GameStatistics::threshold(target, stars + 1) - score) +
                           (stars ? " 分升星" : " 分达标"),
          240, 187, 11, 180);

    const int base = score - orders.getBonus() - orders.getSpecialTotal();
    label("基础 " + to_string(base) + "     特殊单 +" + to_string(orders.getSpecialTotal()) + "     连单 +" +
              to_string(orders.getBonus()),
          240, 170, 11, 330, jade);
    const auto metric = [&](int index, const char* image, const char* title, int value, Color3B color) {
        const float x = 96 + 72 * index;
        box(x, 139, 67, 40, 6, sea);
        if (index == 2)
        {
            art->drawSolidCircle(Vec2(x - 13, 146), 8, 0, 24, gold);
            art->drawSolidCircle(Vec2(x - 13, 146), 6.5f, 0, 24, pine);
            art->drawSegment(Vec2(x - 13, 150), Vec2(x - 13, 146), .9f, gold);
            art->drawSegment(Vec2(x - 13, 146), Vec2(x - 10, 144), .9f, gold);
        }
        else if (index == 4)
        {
            art->drawTriangle(Vec2(x - 12, 154), Vec2(x - 19, 145), Vec2(x - 12, 145), gold);
            art->drawTriangle(Vec2(x - 14, 137), Vec2(x - 7, 147), Vec2(x - 14, 147), gold);
        }
        else
            icon(image, x - 13, 146, 19, 19, 2);
        label(value < 0 ? "关" : to_string(value), x + 12, 146, 15, 28, color);
        label(title, x, 127, 10, 61);
    };
    metric(0, "delivery_station", "完成", orders.getCompletedCount(), jade);
    metric(1, "plate_dirty", "错单", orders.getWrongCount(), coral);
    metric(2, "", "超时", orders.getExpiredCount(), amber);
    metric(3, "meat_burnt", "烧焦", stats.burnt, coral);
    metric(4, "", "最高连单", game.hasCombo() ? stats.bestStreak : -1, jade);

    if (game.isCoop())
    {
        label("P1  出餐 " + to_string(stats.deliveries[0]) + " 单", 155, 108, 11, 134, sky);
        label("P2  出餐 " + to_string(stats.deliveries[1]) + " 单", 325, 108, 11, 134, coral);
    }
    const float y = game.isCoop() ? 91 : 99;
    label("星级门槛", 98, y, 10, 62, jade);
    for (int i = 1; i <= 3; ++i)
    {
        const float x = 173 + (i - 1) * 90;
        for (int k = 0; k < i; ++k)
            star(x - 9 - 10 * k, y, 5.6f, true);
        label(to_string(GameStatistics::threshold(target, i)) + " 分", x + 16, y, 10.5f, 43);
    }
    box(167, 69, 130, 22, 7, clay);
    box(313, 69, 130, 22, 7, sea);
    label("R   再来一局", 167, 69, 12, 116);
    label("M   主菜单", 313, 69, 12, 116);
}

void GameRenderer::drawTutorial()
{
    const int step = game.tutorialStep();
    const char* images[] = {"vegetable_raw", "chopping_station", "vegetable_chopped", "plating_station",
                            "salad",         "delivery_station"};
    const char* actions[] = {"取一份蔬菜",     "切配蔬菜", "取回切好的菜",
                             "将蔬菜放进餐盘", "端起沙拉", "交付第一份沙拉"};
    const char* destinations[] = {"左上取料台", "上方切配台",   "留在切配台旁",
                                  "右下装盘台", "留在装盘台旁", "右下出餐台"};
    box(378, 207, 188, 146, 8, pine);
    label("沙拉练习     " + to_string(step) + " / 6", 378, 266, 13, 160, amber);
    for (int i = 0; i < 6; ++i)
        box(308 + i * 28, 252, 24, 3, 1, i < step ? gold : sea);
    icon(images[step - 1], 378, 225, 42, 42, 2);
    label(actions[step - 1], 378, 195, 14, 172);
    label(destinations[step - 1], 378, 177, 11, 170, jade);
    box(378, 153, 130, 20, 6, clay);
    label(step == 1 ? "按 1  取蔬菜" : "按 E  操作", 378, 153, 12, 120);
}

void GameRenderer::drawKitchen()
{
    const auto& kitchen = game.getKitchen();
    const auto& player = kitchen.getPlayer();
    const auto& plates = kitchen.getPlates();
    const auto& washer = plates.getWasher();
    const int washSeconds = static_cast<int>(std::ceil(washer.getRemaining()));
    const auto* tablePlate = plates.getTablePlate();
    const auto& stove = kitchen.getStove();
    const auto& orders = game.getOrders();
    const auto& right = kitchen.getSecondStove();
    const int lastRight = static_cast<int>(100 * right.getProgress());
    const int lastRightBurn = static_cast<int>(std::ceil(right.getTimeUntilBurn()));
    const int lastSecond = static_cast<int>(std::ceil(game.getRemainingTime()));
    const int lastProgress = static_cast<int>(100 * stove.getProgress());
    const int lastBurnSeconds = static_cast<int>(std::ceil(stove.getTimeUntilBurn()));
    art->drawSolidRect(Vec2(9, 285), Vec2(472, 315), panelColor);
    if (game.inTutorial())
    {
        label("新手练习     /     不计时，不计分", 141, 300, 13, 256, jade);
        label("U   跳过练习", 378, 300, 13, 170, amber);
        drawTutorial();
    }
    else
    {
        label("第 " + to_string(game.getLevel()) + " 关", 40, 300, 14, 56);
        if (lastSecond <= 10)
        {
            const float pulse = .30f + .10f * std::sin(effects.phase * 5);
            box(114, 300, 86, 22, 5, Color4F(pulse, .09f, .10f, 1));
        }
        const auto clockColor = lastSecond <= 10 ? coral : lastSecond <= 30 ? amber : Color3B::WHITE;
        label("剩余 " + to_string(lastSecond) + " 秒", 114, 300, 14, 88, clockColor);
        label("得分 " + to_string(orders.getScore()) + " / " + to_string(game.getTarget()), 218, 300, 14, 110,
              jade);
        std::string combo = game.hasCombo() ? "连单 × " + to_string(orders.getStreak()) : "基础计分";
        if (game.hasCombo() && orders.getStreak() > 0)
            combo += "   " + to_string(int(std::ceil(orders.getComboTime()))) + "秒  奖励+" +
                     to_string(orders.getBonus());
        if (game.getShiftTime() > 0)
            combo += "   " + to_string(int(std::ceil(game.getShiftTime()))) + "秒换位";
        label(combo, 378, 300, 12, 180, amber);
        drawOrders();
    }

    const auto& map = game.getLayout();
    const auto* partner = kitchen.getPartner();
    auto peer = kitchen.findAdjacentStation(map, true);
    const StationTarget station = kitchen.findAdjacentStation(map);
    const auto counter = map.counterAt(player.getRow(), player.getCol());
    const auto peerCounter =
        partner ? map.counterAt(partner->getRow(), partner->getCol()) : StationTarget{-1, -1, 0};

    // 大图只压缩外围墙，留出上下状态栏，把更多显示空间分给可操作格。
    const bool large = map.cols() > 10 || map.rows() > 8;
    const float side = large ? 6.f : 266.f / map.cols();
    const float band = large ? 16.f : 198.f / map.rows();
    const float dx = (266.f - 2 * side) / (map.cols() - 2);
    const float dy = (198.f - 2 * band) / (map.rows() - 2);
    const float w = dx / 2 - 1;
    const float h = dy / 2 - 1.5f;
    const float scale = (std::min)(1.0f, (std::min)(dx / 30.f, dy / 30.f));
    const auto centerX = [dx, side](int col) { return 9.f + side + (col - 0.5f) * dx; };
    const auto centerY = [dy, band](int row) { return 280.5f - band - (row - 0.5f) * dy; };
    if (large)
    {
        art->drawSolidRect(Vec2(9, 82.5f), Vec2(275, 280.5f), panelColor);
        art->drawSolidRect(Vec2(9 + side, 82.5f + band), Vec2(275 - side, 280.5f - band), navy);
    }
    const int theme = (game.getLevel() - 1) * 4;
    // 大地图沿用原来的压缩边框，不挤占行走区域。
    if (large)
    {
        for (int i = 0; i < map.cols() - 2; ++i)
            for (float cy : {82.5f + band / 2, 280.5f - band / 2})
                icon("kitchen_tiles", centerX(i + 1), cy, dx, band, 1, theme + 2);
        for (float cx : {9 + side / 2, 275 - side / 2})
        {
            for (int i = 1; i < map.rows() - 1; ++i)
                icon("kitchen_tiles", cx, centerY(i), side, dy, 1, theme + 2);
            for (float cy : {82.5f + band / 2, 280.5f - band / 2})
                icon("kitchen_tiles", cx, cy, side, band, 1, theme + 3);
        }
    }
    const int border = large ? 1 : 0;
    for (int r = border; r < map.rows() - border; ++r)
    {
        for (int c = border; c < map.cols() - border; ++c)
        {
            const char cell = map.tile(r, c);
            const float x = centerX(c), y = centerY(r);
            bool floor = cell == '.' || cell == 'S';
            Color4F color = cell == '#' ? panelColor
                            : floor     ? Color4F(0.29f, 0.41f, 0.50f, 1)
                                        : Color4F(0.57f, 0.30f, 0.12f, 1);
            art->drawSolidRect(Vec2(x - w, y - h), Vec2(x + w, y + h), color);
            bool edge = (r == 0 || r == map.rows() - 1) && (c == 0 || c == map.cols() - 1);
            int tile = cell == '#' ? (edge ? 3 : 2) : (r + c) % 2;
            icon("kitchen_tiles", x, y, dx, dy, 1, theme + tile);
            if (cell == '#' || floor) continue;
            std::string title, status;
            if (cell == 'B')
            {
                const auto* item = kitchen.getCounterItem(r, c);
                const bool nearFirst = counter.row == r && counter.col == c;
                const bool nearSecond = peerCounter.row == r && peerCounter.col == c;
                const Color4F wood = item ? Color4F(0.47f, 0.30f, 0.16f, 1) : Color4F(0.31f, 0.23f, 0.18f, 1);
                art->drawSolidRect(Vec2(x - w, y - h), Vec2(x + w, y + h), wood);
                title = nearFirst && nearSecond ? "空格/回车"
                        : nearFirst             ? "空格"
                        : nearSecond            ? "回车"
                                                : "备餐";
                status = itemName(item);
            }
            if (cell == 'X')
            {
                title = "压泥";
                status = "熟土豆";
            }
            if (cell == 'I')
            {
                title = "取料";
                status = partner ? "123/789" : "1 2 3";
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
                status = tablePlate ? to_string(tablePlate->getIngredientCount()) + " 份"
                                    : "净" + to_string(plates.getCleanCount());
            }
            if (cell == 'W')
            {
                title = "洗碗";
                status = washer.isBusy() ? to_string(washSeconds) + "秒"
                                         : "脏" + to_string(plates.getDirtyCount());
            }
            if (cell == 'O')
            {
                title = "出餐";
                status = partner ? "E/右Shift" : "E";
            }
            const float size = (std::min)(dx, dy);
            if (icon(stationArt(cell), x, y, size, size, 2))
            {
                std::string detail;
                if (cell == 'C') detail = foodArt(kitchen.getBoard().getIngredient());
                if (cell == 'H' || cell == 'J') detail = foodArt(burner.getIngredient());
                if (cell == 'B') detail = foodArt(kitchen.getCounterItem(r, c));
                if (cell == 'P' && tablePlate) detail = trayArt(*tablePlate);
                if (cell == 'W' && plates.getDirtyCount()) detail = "plate_dirty";
                if (!detail.empty()) icon(detail, x + w * .48f, y + h * .34f, size * .57f, size * .57f, 3);
                if ((cell == 'W' && washer.isBusy()) || (cell == 'P' && !tablePlate) ||
                    ((cell == 'H' || cell == 'J') && burner.getIngredient()))
                {
                    marks->drawSolidRect(Vec2(x - w, y - h + 2), Vec2(x + w, y + 1), navy);
                    label(status, x, y - h * .38f + 1, 9 * scale, 2 * w - 1);
                }
            }
            else
            {
                marks->drawSolidRect(Vec2(x - w, y - h), Vec2(x + w, y + h), panelColor);
                label(title, x, y + h * 0.46f, 11 * scale, 2 * w - 1);
                label(status, x, y - h * 0.39f, 10 * scale, 2 * w - 1);
            }
            if ((cell == 'H' || cell == 'J') && burner.getIngredient())
                marks->drawSolidRect(
                    Vec2(x - w, y - h), Vec2(x - w + 2 * w * burner.getProgress(), y - h + 2),
                    burner.getIngredient()->getState() == IngredientState::cooked ? orange : mint);
            if (((cell == 'H' || cell == 'J') && burner.getIngredient()) || (cell == 'W' && washer.isBusy()))
            {
                const bool wash = cell == 'W';
                const bool burnt = !wash && burner.getIngredient()->getState() == IngredientState::burnt;
                for (int q = 0; q < 3; ++q)
                {
                    float t = std::fmod(effects.phase * 1.35f + q / 3.f, 1.f);
                    marks->drawSolidCircle(
                        Vec2(x - 4 + q * 4 + 2 * std::sin(6 * t), y + h * (.42f + .72f * t)), 1 + t, 0, 10,
                        burnt ? Color4F(.17f, .11f, .1f, 1 - t) : Color4F(wash ? .36f : 1.f, .94f, 1, 1 - t));
                }
            }
            if (game.inTutorial() && cell == game.tutorialTarget())
            {
                const float tip = y + h + 4 + 1.4f * std::sin(effects.phase * 4);
                marks->drawTriangle(Vec2(x, tip), Vec2(x - 6, tip + 7), Vec2(x + 6, tip + 7), gold);
                const float glow = 1.5f + .7f * std::sin(effects.phase * 4);
                for (float pad = 0; pad < glow; pad += .6f)
                    marks->drawRect(Vec2(x - w - pad, y - h - pad), Vec2(x + w + pad, y + h + pad), gold);
            }
            if (partner &&
                ((peer.row == r && peer.col == c) || (peerCounter.row == r && peerCounter.col == c)))
                marks->drawSolidRect(Vec2(x - w, y - h - 2), Vec2(x + w, y - h), orange);
            if ((station.row == r && station.col == c) || (counter.row == r && counter.col == c))
            {
                marks->drawSolidRect(Vec2(x - w, y + h), Vec2(x + w, y + h + 2), mint);
            }
        }
    }
    auto chef = [&](const Player& owner, int i) {
        float x = centerX(owner.getCol()), y = centerY(owner.getRow());
        float f = effects.slide[i] / SceneEffects::slideDuration;
        x += effects.shiftX[i] * dx * f * f;
        y += effects.shiftY[i] * dy * f * f + 2.2f * std::sin(f * 3.14159f);
        float sz = (std::min)(dx, dy);
        std::string name = i ? "player2_" : "player1_";
        if (!icon(name + effects.facing[i], x, y, sz, sz, 4))
        {
            marks->drawSolidCircle(Vec2(x, y), 10 * scale, 0, 24, i ? orange : mint);
            label(i ? "P2" : "P1", x, y, 10 * scale, sz);
        }
        auto item = owner.getPlate() ? trayArt(*owner.getPlate()) : foodArt(owner.getIngredient());
        if (!item.empty()) icon(item, x + sz * .29f, y - sz * .22f, sz * .55f, sz * .55f, 6);
    };
    if (effects.popup > 0)
    {
        float y = 234 + 28 * (SceneEffects::popupDuration - effects.popup);
        marks->drawSolidRect(Vec2(89, y - 10), Vec2(191, y + 10), Color4F(.04f, .37f, .27f, .96f));
        label("+" + to_string(effects.gained) + " 分" +
                  (game.hasCombo() && orders.getStreak() > 1 ? "   连单 ×" + to_string(orders.getStreak())
                                                             : ""),
              140, y, 13, 96);
    }
    chef(player, 0);
    if (partner) chef(*partner, 1);
    const auto describePlate = [](const Plate* tray) {
        if (!tray) return std::string("空");
        const auto& items = tray->getIngredients();
        std::string text = items.empty() ? "空盘" : "盘";
        for (std::size_t i = 0; i < items.size() && i < 3; ++i)
        {
            text += " " + itemName(items[i].get());
        }
        if (items.size() > 3) text += " 共" + to_string(items.size()) + "份";
        return text;
    };
    const auto handText = [&](const Player& owner) {
        return owner.getPlate() ? describePlate(owner.getPlate()) : itemName(owner.getIngredient());
    };
    auto heat = [](const CookingStation& unit, int progress, int burn) {
        std::string text = itemName(unit.getIngredient());
        if (unit.getIsHeating())
        {
            if (unit.getIngredient()->getState() == IngredientState::cooked)
                text += " " + to_string(burn) + "秒后焦";
            else
                text += " " + to_string(progress) + "%";
        }
        return text;
    };
    // 与订单卡片对齐，净盘和待洗分列，装盘区为多食材预留整行。
    art->drawSolidRect(Vec2(284, 82.5f), Vec2(472, 129), panelColor);
    art->drawSolidRect(Vec2(284, 82.5f), Vec2(287, 129), mint);
    const auto statusCell = [this](float x, float y, float width, const std::string& image,
                                   const std::string& text, Color3B color) {
        icon(image, x + 9, y, 14, 14, 2);
        label(text, x + (width + 16) / 2, y, 10.3f, width - 19, color);
    };
    const int clean = plates.getCleanCount();
    const int dirty = plates.getDirtyCount();
    statusCell(289, 121, 89, "plate_clean", "净盘  " + to_string(clean),
               clean == 0   ? coral
               : clean == 1 ? amber
                            : jade);
    std::string washText = "待洗  " + to_string(dirty);
    if (washer.isBusy())
        washText += "  清洗 " + to_string(washSeconds) + "秒";
    else if (!clean && dirty)
        washText += "  请洗盘";
    statusCell(380, 121, 89, washer.isBusy() ? "washing_station" : "plate_dirty", washText,
               washer.isBusy() ? sky
               : dirty         ? amber
                               : subtle);
    statusCell(289, 106, 180, tablePlate ? trayArt(*tablePlate) : "plating_station",
               "装盘台   " + describePlate(tablePlate), Color3B::WHITE);

    // 双炉分别显示进度和烧焦警告，避免一台炉灶的状态影响另一台。
    const auto drawStove = [&](float x, float width, const std::string& name, const CookingStation& unit,
                               int progress, int burn) {
        const auto* item = unit.getIngredient();
        const bool danger = item && item->getState() == IngredientState::burnt;
        const bool urgent = item && item->getState() == IngredientState::cooked && burn <= 2;
        const auto detail = urgent ? "快取！" + to_string(burn) + "秒" : heat(unit, progress, burn);
        statusCell(x, 90.5f, width, "cooking_station", name + detail,
                   (danger || urgent)    ? coral
                   : unit.getIsHeating() ? amber
                                         : subtle);
    };
    if (game.getLevel() == 3)
    {
        drawStove(289, 89, "左炉 ", stove, lastProgress, lastBurnSeconds);
        drawStove(380, 89, "右炉 ", right, lastRight, lastRightBurn);
    }
    else
        drawStove(289, 180, "加热台   ", stove, lastProgress, lastBurnSeconds);
    // 存取键专门指向备餐格，即使身旁还有切配台也能使用。
    auto prepHint = [&](const Player& who, const StationTarget& slot, bool p2) -> std::string {
        if (slot.row < 0) return "";
        std::string prefix = p2 ? "回车" : "空格";
        if (who.getPlate()) return "请先放回餐盘";
        const auto* stockItem = kitchen.getCounterItem(slot.row, slot.col);
        if (who.getIngredient())
        {
            if (stockItem) return "此格已占用";
            return prefix + "放下" + itemName(who.getIngredient());
        }
        return prefix + (stockItem ? "取回" + itemName(stockItem) : "存取（此格为空）");
    };
    drawPlayerCard(player, false, 9, partner ? 229.f : 463.f, handText(player),
                   prepHint(player, counter, false));
    if (partner)
        drawPlayerCard(*partner, true, 243, 229, handText(*partner), prepHint(*partner, peerCounter, true));

    if (game.inTutorial())
    {
        label(effects.noticeTime > 0 ? effects.notice : "W A S D 移动到金框旁，按右侧提示操作", 240, 28, 12,
              455, amber);
        label("完成后从零分开始正式关卡     U 跳过     P 暂停     M 菜单", 240, 10, 10, 455, subtle);
        return;
    }
    const auto guide = game.getGuide();
    const auto hint = !partner && station.tile && station.tile != '.' ? stationHint(station.tile) : guide;
    const bool visible = effects.noticeTime > 0;
    const auto message = visible ? effects.notice : hint.empty() ? guide : hint;
    const bool warning =
        message.find("超时") != std::string::npos || message.find("烧焦") != std::string::npos;
    label(message, 240, 28, 11, 455, warning ? coral : visible ? amber : subtle);
    label("H  操作说明       P  暂停       R  重开       M  菜单       N  " +
              std::string(audio.isMuted() ? "开启声音" : "静音"),
          240, 10, 10, 455, subtle);
}

void GameRenderer::drawOrders()
{
    const auto& orders = game.getOrders();
    // 预留公共状态栏，四张订单同时出现时缩小行距。
    const float wait = game.getNextOrderDelay();
    const float room = wait >= 0 ? 134.f : 150.f;
    const float step = (std::min)(50.f, room / (std::max)(1.f, float(orders.getOrders().size())));
    const float height = step - 3;
    float top = 280;
    for (const auto& order : orders.getOrders())
    {
        const auto& recipe = order.getRecipe();
        float time = order.getRemainingTime();
        art->drawSolidRect(Vec2(284, top - height), Vec2(472, top), panelColor);
        const bool rush = order.getKind() == OrderKind::rush;
        const bool vip = order.getKind() == OrderKind::vip;
        const Color4F accent = vip ? Color4F(0.70f, 0.54f, 1.f, 1.f) : rush ? orange : mint;
        art->drawSolidRect(Vec2(284, top - height), Vec2(287, top), time <= 10 ? red : accent);
        if (time <= 10)
        {
            const float width = 2 + 1.2f * std::sin(effects.phase * 5);
            art->drawSolidRect(Vec2(472 - width, top - height), Vec2(472, top), red);
        }
        const std::string tag = rush ? "加急 " : vip ? "VIP " : "";
        std::string points = to_string(order.getBaseReward());
        if (rush || vip) points += "+" + to_string(order.getSpecialBonus());
        icon(dishArt(recipe.getName()), 308, top - height / 2, height - 5, height - 5, 2);
        label(tag + recipe.getName() + "   " + points + " 分   " +
                  to_string(static_cast<int>(std::ceil(time))) + " 秒",
              398, top - height * .28f, 12, 138, time <= 10 ? coral : Color3B::WHITE);
        std::string detail;
        for (const auto& req : recipe.getRequirements())
        {
            if (!detail.empty()) detail += " + ";
            detail += requirement(req);
        }
        label(detail, 398, top - height * .72f, 10.5f, 138);
        const float fraction = (std::max)(0.f, (std::min)(1.f, time / (std::max)(.01f, order.getDuration())));
        art->drawSolidRect(Vec2(287, top - height), Vec2(287 + 185 * fraction, top - height + 2),
                           time <= 10 ? red : accent);
        top -= step;
    }

    if (wait >= 0)
        label("下一单还有 " + to_string(static_cast<int>(std::ceil(wait))) + " 秒", 378, top - 7, 10, 177,
              subtle);
}

void GameRenderer::drawPlayerCard(const Player& owner, bool second, float left, float width,
                                  const std::string& held, const std::string& hint)
{
    const auto accent = second ? coral : sky;
    art->drawSolidRect(Vec2(left, 39), Vec2(left + width, 78), panelColor);
    art->drawSolidRect(Vec2(left, 39), Vec2(left + 3, 78), Color4F(accent));
    // 常驻厨师头像，手持栏独立显示食材或餐盘。
    art->drawSolidCircle(Vec2(left + 23, 58.5f), 16, 0, 32, navy);
    icon(second ? "player2_front" : "player1_front", left + 23, 58.5f, 30, 30, 4);
    label(second ? "P2" : "P1", left + 53, 66, 12, 24, accent);
    const auto image = owner.getPlate() ? trayArt(*owner.getPlate()) : foodArt(owner.getIngredient());
    if (!image.empty()) icon(image, left + width / 2 - 8, 66, 17, 17, 4);
    label("手持   " + held, left + width * .75f, 66, 11, width * .5f - 9);
    if (game.inTutorial())
    {
        label("本次练习只需移动、取菜和操作", 240, 49, 10, 384, subtle);
        return;
    }
    const std::string controls =
        second ? "右Shift 操作    / 丢弃    回车 存取" : "E 操作    Q 丢弃    空格 存取";
    label(hint.empty() ? controls : hint, left + (width + 38) / 2, 49, 10, width - 47,
          hint.empty() ? subtle : accent);
}

void GameRenderer::drawHelp()
{
    art->drawSolidRect(Vec2(36, 30), Vec2(444, 290), navy);
    art->drawSolidRect(Vec2(36, 287), Vec2(444, 290), mint);
    label("操作说明    ·    已暂停", 240, 263, 18, 370);
    label("P1", 218, 230, 14, 120, sky);
    label(game.isCoop() ? "P2" : "P2（未启用）", 355, 230, 14, 145, coral);
    const char* rows[][3] = {{"移动", "W A S D", "方向键"},
                             {"取料", "1 / 2 / 3", "7 / 8 / 9"},
                             {"操作", "E", "右 Shift 或 F"},
                             {"丢弃", "Q", "斜杠 或 G"},
                             {"备餐台存取", "空格", "回车"}};
    float y = 205;
    for (const auto& row : rows)
    {
        label(row[0], 101, y, 12, 110, subtle);
        label(row[1], 218, y, 12, 114);
        label(row[2], 355, y, 12, 143);
        y -= 23;
    }
    label("同菜按下单顺序交付    ·    订单分数为基础分 + 奖励", 240, 82, 11, 388, amber);
    label("H / P 继续      R 重开      M 菜单      N 声音", 240, 52, 12, 380);
}
