
#include "ChoppingStation.h"

// 构造函数
ChoppingStation::ChoppingStation()
    : WorkStation("Chopping Station")
{
}

// 执行切配操作
bool ChoppingStation::process(IngredientRuleManager& ruleManager)
{
    // 1. 判断工位是否有食材
    if (isEmpty())
    {
        return false;
    }

    // 2. 判断食材是否允许切配
    if (!ruleManager.canChop(*ingredient))
    {
        return false;
    }

    // 3. 执行切配
    ruleManager.chop(*ingredient);

    return true;
}
