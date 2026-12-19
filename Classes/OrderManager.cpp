#include "OrderManager.h"

#include <algorithm>

bool OrderManager::addOrder(const Order& order)
{
    if (order.isExpired())
        return false;
    orders.push_back(order);
    return true;
}

const std::vector<Order>& OrderManager::getOrders() const { return orders; }
int OrderManager::getScore() const { return score; }
int OrderManager::getCompletedCount() const { return completedCount; }
int OrderManager::getExpiredCount() const { return expiredCount; }

void OrderManager::update(float dt)
{
    if (dt <= 0) return;
    comboTime -= dt;
    if (comboTime <= 0) breakCombo();
    for (auto it = orders.begin(); it != orders.end(); )
    {
        it->update(dt);
        if (it->isExpired())
        {
            expiredRecipes.push_back(it->getRecipe());
            ++expiredCount;
            breakCombo();
            it = orders.erase(it);
        }
        else
            ++it;
    }
}

bool OrderManager::completeOrder(Plate& plate)
{
    if (plate.getIngredientCount() == 0)
        return false;
    for (const auto& item : plate.getIngredients())
        if (!item || item->getState() == IngredientState::burnt)
            return false;

    // 按加入顺序匹配，成功后立即返回，防止同一道菜重复得分。
    for (auto it = orders.begin(); it != orders.end(); ++it)
    {
        if (!it->isExpired() && it->getRecipe().matches(plate))
        {
            if (comboEnabled)
            {
                ++streak;
                lastBonus = (std::min)(15, 5 * (streak-1));
                comboTime = 20;
                bonus += lastBonus;
            }
            score += it->getReward() + lastBonus;
            ++completedCount;
            orders.erase(it);
            plate.clear();
            return true;
        }
    }
    return false;
}

void OrderManager::reset()
{
    breakCombo();
    bonus = 0;
    orders.clear();
    expiredRecipes.clear();
    score = completedCount = expiredCount = 0;
}

bool OrderManager::matchesExpiredOrder(const Plate& plate) const
{
    return std::any_of(expiredRecipes.begin(), expiredRecipes.end(),
        [&plate](const Recipe& recipe) {
            return recipe.matches(plate);
        });
}
