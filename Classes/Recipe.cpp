#include "Recipe.h"

#include <algorithm>

// 构造函数
Recipe::Recipe(
    const std::string& name,
    const std::vector<IngredientRequirement>& requirements)
    : recipeName(name),
    requirements(requirements)
{
}

// 获取菜谱名称
std::string Recipe::getName() const
{
    return recipeName;
}

// 判断餐盘是否符合菜谱
bool Recipe::matches(const Plate& plate) const
{
    return requirements.size() == plate.getIngredients().size() && compare(plate).exact();
}

RecipeDifference Recipe::compare(const Plate& plate) const
{
    RecipeDifference result;
    result.missing = requirements;

    // 先消去完全相同的食材，避免提前配对消耗后面需要的加工状态。
    for (const auto& item : plate.getIngredients())
    {
        if (!item)
        {
            result.invalid = true;
            return result;
        }
        const IngredientRequirement actual{item->getType(), item->getState()};
        const auto match = std::find_if(result.missing.begin(), result.missing.end(),
            [actual](const IngredientRequirement& need) {
                return need.type == actual.type && need.state == actual.state;
            });
        if (match == result.missing.end())
        {
            result.extra.push_back(actual);
        }
        else
        {
            result.missing.erase(match);
            ++result.matched;
        }
    }

    // 剩余的同类食材只记一次加工错误，不重复报告缺料和多料。
    for (auto it = result.extra.begin(); it != result.extra.end(); )
    {
        const auto need = std::find_if(result.missing.begin(), result.missing.end(),
            [it](const IngredientRequirement& req) { return req.type == it->type; });
        if (need == result.missing.end())
        {
            ++it;
            continue;
        }
        result.wrongState.push_back({*need, it->state});
        result.missing.erase(need);
        it = result.extra.erase(it);
    }
    return result;
}
