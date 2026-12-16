#include "Order.h"

Order::Order(const Recipe& recipe, float seconds, int reward)
    : recipe(recipe), remainingTime(seconds > 0 ? seconds : 0),
      reward(reward > 0 ? reward : 0)
{
}

const Recipe& Order::getRecipe() const { return recipe; }
float Order::getRemainingTime() const { return remainingTime; }
int Order::getReward() const { return reward; }
bool Order::isExpired() const { return remainingTime <= 0; }

void Order::update(float dt)
{
    if (dt > 0)
        remainingTime = dt >= remainingTime ? 0 : remainingTime - dt;
}
