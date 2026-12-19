#pragma once
#include "Recipe.h"
#include "RewardPolicy.h"

class Order
{
private:
    Recipe recipe;
    float duration;
    float remainingTime;
    int baseReward;
    OrderKind kind;

public:
    Order(const Recipe& recipe, float seconds, int reward, OrderKind kind = OrderKind::normal);
    const Recipe& getRecipe() const;
    float getDuration() const { return duration; }
    float getRemainingTime() const;
    OrderKind getKind() const { return kind; }
    int getBaseReward() const { return baseReward; }
    int getSpecialBonus() const;
    // 当前可得订单分，不包含跨订单的连击奖励。
    int getReward() const;
    bool isExpired() const;
    void update(float dt);
};
