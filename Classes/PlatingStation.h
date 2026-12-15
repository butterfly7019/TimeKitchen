
#pragma once

#include "WorkStation.h"

// 装盘工位
class PlatingStation : public WorkStation
{
public:
    // 构造函数
    PlatingStation();

    // 检查食材是否符合装盘条件
    bool process(IngredientRuleManager& ruleManager) override;
};
