#include <algorithm>
#include "CookingStation.h"

// 构造函数
CookingStation::CookingStation()
    : WorkStation("Cooking Station"),
    elapsedTime(0.0f),
    cookingDuration(5.0f),
    burningDuration(3.0f),
    isHeating(false)
{
}

// 开始加热
bool CookingStation::process(IngredientRuleManager& ruleManager)
{
    // 工位没有食材
    if (isEmpty())
    {
        return false;
    }

    // 已经在加热，不重复启动
    if (isHeating)
    {
        return false;
    }

    // 检查食材能否加热
    if (!ruleManager.canCook(*ingredient))
    {
        return false;
    }

    // 开始加热
    elapsedTime = 0.0f;
    isHeating = true;

    return true;
}

// 每帧更新加热状态
void CookingStation::update(
    float dt,
    IngredientRuleManager& ruleManager)
{
    // 没有食材时，停止加热并重置计时
    if (isEmpty())
    {
        elapsedTime = 0.0f;
        isHeating = false;
        return;
    }

    // 当前没有启动加热
    if (!isHeating)
    {
        return;
    }

    // 累计加热时间
    if (dt <= 0) return;
    elapsedTime += dt;

    // 达到熟食时间
    if (elapsedTime >= cookingDuration &&
        ingredient->getState() != IngredientState::cooked &&
        ingredient->getState() != IngredientState::burnt)
    {
        ruleManager.cook(*ingredient);
    }

    // 熟食后继续加热，达到烧焦时间
    if (elapsedTime >= cookingDuration + burningDuration &&
        ingredient->getState() == IngredientState::cooked)
    {
        ruleManager.burnt(*ingredient);
        isHeating = false;
    }
}

// 获取加热进度
float CookingStation::getProgress() const
{
    if (!isHeating)
    {
        return 0.0f;
    }

    float progress = elapsedTime / cookingDuration;

    if (progress > 1.0f)
    {
        progress = 1.0f;
    }

    return progress;
}

float CookingStation::getTimeUntilBurn() const
{
    if (!isHeating)
    {
        return 0.0f;
    }

    return (std::max)(0.0f, cookingDuration + burningDuration - elapsedTime);
}

// 判断是否正在加热
bool CookingStation::getIsHeating() const
{
    return isHeating;
}

// 通过 WorkStation& 取走食材也会走这里，不能等下一帧才清零。
std::unique_ptr<Ingredient> CookingStation::takeIngredient()
{
    auto item = WorkStation::takeIngredient();
    elapsedTime = 0.0f;
    isHeating = false;
    return item;
}
