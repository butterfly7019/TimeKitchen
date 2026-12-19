#include "OrderManager.h"

#include <algorithm>

bool OrderManager::addOrder(const Order& order)
{
    if (order.isExpired())
    {
        return false;
    }
    orders.push_back(order);
    return true;
}

void OrderManager::update(float dt)
{
    if (dt <= 0.0f)
    {
        return;
    }
    scoring.update(dt);
    for (auto it = orders.begin(); it != orders.end(); )
    {
        it->update(dt);
        if (it->isExpired())
        {
            expiredRecipes.push_back(it->getRecipe());
            scoring.breakCombo();
            it = orders.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

bool OrderManager::completeOrder(Plate& plate)
{
    // 同一道菜即使曾有订单超时，也优先结算最先加入的有效订单。
    const auto match = std::find_if(orders.begin(), orders.end(),
        [&plate](const Order& order) {
            return !order.isExpired() && order.getRecipe().matches(plate);
        });
    if (match == orders.end())
    {
        return false;
    }

    scoring.recordDelivery(match->getReward());
    ++completedCount;
    orders.erase(match);
    plate.clear();
    return true;
}

void OrderManager::reset()
{
    scoring.reset();
    orders.clear();
    expiredRecipes.clear();
    completedCount = 0;
}

bool OrderManager::matchesExpiredOrder(const Plate& plate) const
{
    return std::any_of(expiredRecipes.begin(), expiredRecipes.end(),
        [&plate](const Recipe& recipe) {
            return recipe.matches(plate);
        });
}
