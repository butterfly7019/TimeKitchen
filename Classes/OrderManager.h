#pragma once

#include <vector>

#include "Order.h"
#include "ScoreManager.h"

enum class DishStatus { empty, burnt, ready, expired, noOrder, unrelated, ambiguous, incomplete };

struct DishDiagnosis
{
    DishStatus status = DishStatus::unrelated;
    std::string recipeName;
    RecipeDifference difference;
};

class OrderManager
{
public:
    // 只读预检，不修改订单、分数、连击或餐盘。
    DishDiagnosis inspect(const Plate& plate) const;
    bool addOrder(const Order& order);
    void update(float dt);
    void reset();

    const std::vector<Order>& getOrders() const { return orders; }
    int getCompletedCount() const { return completedCount; }
    int getWrongCount() const { return wrongCount; }
    int getExpiredCount() const { return static_cast<int>(expiredRecipes.size()); }

    void setCombo(bool enabled) { scoring.setCombo(enabled); }
    int getSpecialTotal() const { return scoring.getSpecialTotal(); }
    int getLastSpecialBonus() const { return scoring.getLastSpecialBonus(); }
    int getScore() const { return scoring.getScore(); }
    int getStreak() const { return scoring.getStreak(); }
    int getBonus() const { return scoring.getBonus(); }
    int getLastBonus() const { return scoring.getLastBonus(); }
    float getComboTime() const { return scoring.getComboTime(); }

private:
    // 仅允许交付台对通过校验的餐盘进行结算。
    friend class DeliveryStation;
    bool completeOrder(Plate& plate);
    bool matchesExpiredOrder(const Plate& plate) const;
    void breakCombo() { scoring.breakCombo(); }

    std::vector<Order> orders;
    std::vector<Recipe> expiredRecipes;
    int completedCount = 0;
    int wrongCount = 0;
    ScoreManager scoring;
};
