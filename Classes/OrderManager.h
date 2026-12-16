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

public:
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
