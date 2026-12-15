
#include "Plate.h"
#include <utility>

// 添加食材
bool Plate::addIngredient(
    std::unique_ptr<Ingredient>& newIngredient)
{
    // 检查传入的食材是否为空
    if (newIngredient == nullptr)
    {
        return false;
    }

    // 将食材的所有权转移到餐盘
    ingredients.push_back(std::move(newIngredient));

    return true;
}

// 获取食材数量
int Plate::getIngredientCount() const
{
    return static_cast<int>(ingredients.size());
}

// 获取餐盘中的食材
const std::vector<std::unique_ptr<Ingredient>>&
Plate::getIngredients() const
{
    return ingredients;
}

// 清空餐盘
void Plate::clear()
{
    ingredients.clear();
}
