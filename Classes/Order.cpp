#include "Order.h"

Order::Order(const Recipe& recipe, float seconds, int reward, OrderKind kind)
    : recipe(recipe), duration(seconds > 0 ? seconds : 0), remainingTime(duration),
      baseReward(reward > 0 ? reward : 0), kind(kind)
{
}

const Recipe& Order::getRecipe() const { return recipe; }
float Order::getRemainingTime() const { return remainingTime; }
int Order::getSpecialBonus() const
{
    if (isExpired()) return 0;
    return RewardPolicy::forKind(kind).bonus(remainingTime, duration);
}

int Order::getReward() const
{
    return isExpired() ? 0 : baseReward + getSpecialBonus();
}

bool Order::isExpired() const { return remainingTime <= 0; }

void Order::update(float dt)
{
    if (dt > 0)
        remainingTime = dt >= remainingTime ? 0 : remainingTime - dt;
}
