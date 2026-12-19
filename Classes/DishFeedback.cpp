#include "DishFeedback.h"

#include <algorithm>
#include "OrderManager.h"

namespace
{
    using State = IngredientState;
    using Type = IngredientType;

    std::string foodName(const IngredientRequirement& food)
    {
        const std::string name = food.type == Type::potato ? "土豆" :
            food.type == Type::meat ? "肉" : "蔬菜";
        switch (food.state)
        {
        case State::raw: return "生" + name;
        case State::chopped: return "切好的" + name;
        case State::cooked: return "熟" + name;
        case State::mashed: return "土豆泥";
        case State::burnt: return "烧焦的" + name;
        }
        return name;
    }

    // 同类多份合并显示，避免提示被重复食材挤满。
    std::string summarize(const std::vector<IngredientRequirement>& foods)
    {
        const auto& first = foods.front();
        const auto count = std::count_if(foods.begin(), foods.end(),
            [&first](const IngredientRequirement& item) {
                return item.type == first.type && item.state == first.state;
            });
        std::string text = foodName(first);
        if (count > 1) text += "×" + std::to_string(count);
        if (static_cast<std::size_t>(count) < foods.size()) text += "等";
        return text;
    }
}

std::string DishFeedback::describe(const DishDiagnosis& diagnosis)
{
    switch (diagnosis.status)
    {
    case DishStatus::empty: return "空盘，请先装菜";
    case DishStatus::burnt: return "食材已烧焦，不能交付";
    case DishStatus::ready: return diagnosis.recipeName + "可交付";
    case DishStatus::expired: return "该菜品的订单已超时";
    case DishStatus::noOrder: return "暂无有效订单";
    case DishStatus::unrelated: return "没有匹配的菜品";
    case DishStatus::ambiguous: return "有多种可能，请核对订单配方";
    case DishStatus::incomplete: break;
    }

    const auto& diff = diagnosis.difference;
    std::string text = "对照" + diagnosis.recipeName;
    if (!diff.wrongState.empty())
    {
        const auto& issue = diff.wrongState.front();
        text += "，需要" + foodName(issue.expected) + "，盘中是" +
            foodName({issue.expected.type, issue.actual});
    }
    if (!diff.missing.empty()) text += "，缺少" + summarize(diff.missing);
    if (!diff.extra.empty()) text += "，多了" + summarize(diff.extra);
    return text;
}

std::string DishFeedback::cannotPlate(const Ingredient& item)
{
    if (item.getState() == State::burnt) return "食材已烧焦，按 Q 丢弃";
    if (item.getType() == Type::vegetable) return "蔬菜还没切，请先到切配台";
    if (item.getType() == Type::meat) return "肉还没熟，请先到加热台";
    return item.getState() == State::raw ? "土豆需先切配，再加热" : "土豆还需加热";
}
