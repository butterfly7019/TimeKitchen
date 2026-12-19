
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

// 记录同种食材的目标状态和实际状态。
struct StateMismatch
{
    IngredientRequirement expected;
    IngredientState actual;
};

// 每份食材只参与一次配对，诊断和交付使用同一套匹配规则。
struct RecipeDifference
{
    std::vector<IngredientRequirement> missing;
    std::vector<IngredientRequirement> extra;
    std::vector<StateMismatch> wrongState;
    std::size_t matched = 0;
    bool invalid = false;

    std::size_t changes() const { return missing.size() + extra.size() + wrongState.size(); }
    bool exact() const { return !invalid && changes() == 0; }
};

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

    // 比较配方差异，食材放入顺序不影响结果。
    RecipeDifference compare(const Plate& plate) const;
    bool matches(const Plate& plate) const;
};

