
#pragma once

#include <memory>
#include <string>

#include "Ingredient.h"
#include "IngredientRuleManager.h"

class WorkStation
{
protected:
    // 工位中存放的食材
    // nullptr 表示工位当前为空
    std::unique_ptr<Ingredient> ingredient;

    // 工位名称
    std::string stationName;

public:
    // 构造函数
    WorkStation(const std::string& name);

    // 虚析构函数
    virtual ~WorkStation();

    // 判断工位是否为空
    bool isEmpty() const;

    // 将食材放入工位
    bool putIngredient(std::unique_ptr<Ingredient>& newIngredient);

    // 从工位取出食材
    virtual std::unique_ptr<Ingredient> takeIngredient();

    // 获取工位中的食材
    const Ingredient* getIngredient() const;

    // 获取工位名称
    std::string getName() const;

    // 执行工位加工，由派生类实现
    virtual bool process(IngredientRuleManager& ruleManager) = 0;
};

