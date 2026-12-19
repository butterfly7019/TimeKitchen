#pragma once

#include <string>

struct DishDiagnosis;
class Ingredient;

// 仅负责将规则层的结果转换为玩家可读的中文提示。
namespace DishFeedback
{
    std::string describe(const DishDiagnosis& diagnosis);
    std::string cannotPlate(const Ingredient& item);
}
