#pragma once
#include "Recipe.h"

class Order
{
private:
    Recipe recipe;
    float remainingTime;
    int reward;

public:
    Order(const Recipe& recipe, float seconds, int reward);
    const Recipe& getRecipe() const;
    float getRemainingTime() const;
    int getReward() const;
    bool isExpired() const;
    void update(float dt);
};
