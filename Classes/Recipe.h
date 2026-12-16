
#pragma once

#include <string>
#include <vector>

#include "Ingredient.h"
#include "Plate.h"

// 单个食材的配方要求
struct IngredientRequirement
{
    IngredientType type;
    IngredientState state;
};

// 菜谱类
class Recipe
{
private:
    // 菜谱名称
    std::string recipeName;

    // 菜谱所需的食材
    std::vector<IngredientRequirement> requirements;

public:
    // 构造函数
    Recipe(const std::string& name,
        const std::vector<IngredientRequirement>& requirements);

    // 获取菜谱名称
    std::string getName() const;
    const std::vector<IngredientRequirement>& getRequirements() const { return requirements; }

    // 判断餐盘是否符合菜谱
    bool matches(const Plate& plate) const;
};

