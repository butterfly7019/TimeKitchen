#pragma once
#include "Order.h"

class OrderManager
{
private:
    std::vector<Order> orders;
    int score = 0;
    int completedCount = 0;
    int expiredCount = 0;

public:
    bool addOrder(const Order& order);
    const std::vector<Order>& getOrders() const;
    int getScore() const;
    int getCompletedCount() const;
    int getExpiredCount() const;
    void update(float dt);
    bool completeOrder(Plate& plate);
    void reset();
};
