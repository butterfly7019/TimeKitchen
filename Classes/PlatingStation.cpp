
#include "PlatingStation.h"

// 构造函数
PlatingStation::PlatingStation()
    : WorkStation("Plating Station")
{
}

// 检查食材是否符合装盘条件
bool PlatingStation::process(IngredientRuleManager& ruleManager)
{
    // 1. 工位为空，无法装盘
    if (isEmpty())
    {
        return false;
    }

    // 2. 检查食材是否符合装盘条件
    if (!ruleManager.canPlate(*ingredient))
    {
        return false;
    }

    // 3. 食材符合装盘条件
    return true;
}
