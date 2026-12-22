#pragma once
#include "Order.h"
#include <vector>
#include <string>

struct OrderConfig
{
    Recipe recipe;
    float timeoutSeconds;
    int reward;
    float arrival;
    OrderKind kind;
    OrderConfig(const Recipe& dish, float seconds, int points, float at = 0,
                OrderKind kind = OrderKind::normal)
        : recipe(dish), timeoutSeconds(seconds), reward(points), arrival(at), kind(kind) {}
};

struct LevelConfig
{
    const char* name;
    float timeLimitSeconds;
    int targetScore;
    int plateCount;
    float washSeconds;
    std::vector<std::string> layout;
    std::vector<OrderConfig> orders;
    float shiftInterval = 0;
};

const LevelConfig& configFor(int number);
