#include "OrderManager.h"

#include <algorithm>
#include <utility>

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

    scoring.recordDelivery(match->getBaseReward(), match->getSpecialBonus());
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
    wrongCount = 0;
}

bool OrderManager::matchesExpiredOrder(const Plate& plate) const
{
    return std::any_of(expiredRecipes.begin(), expiredRecipes.end(),
        [&plate](const Recipe& recipe) {
            return recipe.matches(plate);
        });
}

DishDiagnosis OrderManager::inspect(const Plate& plate) const
{
    DishDiagnosis best;
    if (plate.getIngredientCount() == 0)
    {
        best.status = DishStatus::empty;
        return best;
    }
    for (const auto& item : plate.getIngredients())
    {
        if (!item) return best;
        if (item->getState() == IngredientState::burnt)
        {
            best.status = DishStatus::burnt;
            return best;
        }
    }

    for (const auto& order : orders)
    {
        if (order.isExpired()) continue;
        const auto& recipe = order.getRecipe();
        auto diff = recipe.compare(plate);
        if (diff.exact())
        {
            best.status = DishStatus::ready;
            best.recipeName = recipe.getName();
            best.difference = std::move(diff);
            return best;
        }
        if (diff.matched == 0 && diff.wrongState.empty()) continue;

        // 优先选择改动份数最少的菜谱，平局时优先保留更多已正确加工的食材。
        const auto& previous = best.difference;
        if (best.status == DishStatus::unrelated || diff.changes() < previous.changes() ||
            (diff.changes() == previous.changes() && diff.matched > previous.matched))
        {
            best.status = DishStatus::incomplete;
            best.recipeName = recipe.getName();
            best.difference = std::move(diff);
        }
        else if (diff.changes() == previous.changes() && diff.matched == previous.matched &&
                 best.recipeName != recipe.getName())
        {
            best.status = DishStatus::ambiguous;
        }
    }
    // 没有完全匹配的有效订单时，超时菜品优先于相似菜谱。
    if (matchesExpiredOrder(plate)) best.status = DishStatus::expired;
    else if (orders.empty()) best.status = DishStatus::noOrder;
    if (best.status != DishStatus::incomplete)
    {
        best.recipeName.clear();
        best.difference = RecipeDifference{};
    }
    return best;
}
