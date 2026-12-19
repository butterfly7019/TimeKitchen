
#pragma once

#include <vector>
#include <memory>

#include "Ingredient.h"

// 餐盘类
class Plate
{
private:
    // 保存餐盘中的多个食材
    std::vector<std::unique_ptr<Ingredient>> ingredients;

public:
    // 添加食材
    bool addIngredient(std::unique_ptr<Ingredient>& newIngredient);

    // 获取食材数量
    int getIngredientCount() const;

    // 获取餐盘中的食材
    const std::vector<std::unique_ptr<Ingredient>>& getIngredients() const;

    // 清空餐盘
    void clear();
};
