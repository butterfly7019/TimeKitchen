#include "Recipe.h"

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
    // 获取餐盘中的食材
    const auto& ingredients = plate.getIngredients();

    // 食材数量必须完全一致
    if (ingredients.size() != requirements.size())
    {
        return false;
    }

    // 记录每份食材是否已经匹配
    std::vector<bool> matched(ingredients.size(), false);

    // 遍历每一条配方要求
    for (const auto& requirement : requirements)
    {
        bool found = false;

        // 在餐盘中寻找符合要求的食材
        for (size_t i = 0; i < ingredients.size(); i++)
        {
            // 跳过已经匹配过的食材
            if (matched[i])
            {
                continue;
            }

            // 检查食材指针是否为空
            if (ingredients[i] == nullptr)
            {
                continue;
            }

            // 检查食材类型和加工状态
            if (ingredients[i]->getType() == requirement.type &&
                ingredients[i]->getState() == requirement.state)
            {
                matched[i] = true;
                found = true;
                break;
            }
        }

        // 没有找到符合要求的食材
        if (!found)
        {
            return false;
        }
    }

    return true;
}