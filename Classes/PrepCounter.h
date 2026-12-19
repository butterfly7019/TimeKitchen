#pragma once

#include "WorkStation.h"

// 一个格子暂存一份食材，沿用工位的独占所有权，不改变加工状态。
class PrepCounter final : public WorkStation
{
public:
    PrepCounter() : WorkStation("备餐台") {}

    // 备餐台只允许存取，不接受加工指令。
    bool process(IngredientRuleManager&) override { return false; }
};
