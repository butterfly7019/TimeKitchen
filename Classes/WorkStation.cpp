
#include "WorkStation.h"
#include <utility>

// 构造函数
WorkStation::WorkStation(const std::string& name)
    : ingredient(nullptr), stationName(name)
{
}

// 析构函数
WorkStation::~WorkStation()
{
}

// 判断工位是否为空
bool WorkStation::isEmpty() const
{
    return ingredient == nullptr;
}

// 放入食材
bool WorkStation::putIngredient(std::unique_ptr<Ingredient>& newIngredient)
{
    // 工位已经有食材，或者传入的食材为空
    if (!isEmpty() || newIngredient == nullptr)
    {
        return false;
    }

    // 转移食材所有权
    ingredient = std::move(newIngredient);

    return true;
}

// 取出食材
std::unique_ptr<Ingredient> WorkStation::takeIngredient()
{
    if (isEmpty())
    {
        return nullptr;
    }

    return std::move(ingredient);
}

// 获取食材
const Ingredient* WorkStation::getIngredient() const
{
    return ingredient.get();
}

// 获取工位名称
std::string WorkStation::getName() const
{
    return stationName;
}
