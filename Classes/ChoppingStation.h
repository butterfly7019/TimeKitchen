
#pragma once

#include "WorkStation.h"

// 切配工位
class ChoppingStation : public WorkStation
{
public:
    // 构造函数
    ChoppingStation();

    // 执行切配操作
    bool process(IngredientRuleManager& ruleManager) override;
};

