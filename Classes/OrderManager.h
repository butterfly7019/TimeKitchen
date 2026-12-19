#pragma once
#include "Order.h"

class OrderManager
{
private:
    std::vector<Order> orders;
    std::vector<Recipe> expiredRecipes;
    int score = 0;
    int completedCount = 0;
    int expiredCount = 0;

    int streak = 0, bonus = 0, lastBonus = 0;
    float comboTime = 0;
    bool comboEnabled = true;
public:
    void breakCombo() { streak = lastBonus = 0; comboTime = 0; }
    void setCombo(bool on) { comboEnabled = on; breakCombo(); }
    int getStreak() const { return streak; }
    int getBonus() const { return bonus; }
    int getLastBonus() const { return lastBonus; }
    float getComboTime() const { return comboTime; }
    bool addOrder(const Order& order);
    bool matchesExpiredOrder(const Plate& plate) const;
    const std::vector<Order>& getOrders() const;
    int getScore() const;
    int getCompletedCount() const;
    int getExpiredCount() const;
    void update(float dt);
    bool completeOrder(Plate& plate);
    void reset();
};
