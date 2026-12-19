#pragma once

#include <vector>

#include "Order.h"
#include "ScoreManager.h"

class OrderManager
{
public:
    bool addOrder(const Order& order);
    void update(float dt);
    void reset();

    const std::vector<Order>& getOrders() const { return orders; }
    int getCompletedCount() const { return completedCount; }
    int getExpiredCount() const { return static_cast<int>(expiredRecipes.size()); }

    void setCombo(bool enabled) { scoring.setCombo(enabled); }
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
    ScoreManager scoring;
};
