#include "GameManager.h"
#include <algorithm>

void GameManager::start()
{
    target = 30;
    remaining = 180.0f;
    layout = {"#######", "#ICHPO#", "#.....#", "#..S..#", "#.....#", "#######"};
    kitchen.reset(new PlayerInteraction);
    orders.reset();
    using T = IngredientType;
    using S = IngredientState;
    Recipe salad("沙拉", {{T::vegetable, S::chopped}});
    Recipe steak("肉排", {{T::meat, S::cooked}});
    Recipe combo("拼盘", {{T::potato, S::cooked}, {T::vegetable, S::chopped}});
    orders.addOrder(Order(salad, 90, 10));
    orders.addOrder(Order(steak, 120, 20));
    orders.addOrder(Order(combo, remaining, 30));
    feedback = "站在工位下方，取料按 1 菜  2 肉  3 土豆";
    state = GameState::playing;
}

void GameManager::handleKey(char key)
{
    if (key == 'M')
    {
        state = GameState::menu;
        return;
    }
    if (state == GameState::menu)
    {
        if (key == 'E') start();
        return;
    }
    if (key == 'R') { start(); return; }
    if (state == GameState::result) return;
    if (key == 'P')
    {
        state = state == GameState::playing ? GameState::paused : GameState::playing;
        return;
    }
    if (state != GameState::playing) return;
    feedback = kitchen->act(key, layout, orders);
    if (orders.getOrders().empty()) state = GameState::result;
}

void GameManager::update(float dt)
{
    if (state != GameState::playing || !(dt > 0)) return;
    dt = (std::min)(dt, remaining);
    remaining -= dt;
    int expired = orders.getExpiredCount();
    const auto& stove = kitchen->getStove();
    bool heating = stove.getIsHeating();
    orders.update(dt);
    kitchen->update(dt);
    bool burnt = heating && !stove.getIsHeating();
    if (expired != orders.getExpiredCount() || burnt)
    {
        feedback = burnt ? "食材已烧焦，取回后按 Q 丢弃 " : "";
        if (expired != orders.getExpiredCount()) feedback += "订单已超时";
    }
    if (remaining <= 0 || orders.getOrders().empty()) state = GameState::result;
}
