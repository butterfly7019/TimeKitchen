#include "IngredientRuleManager.h"

//判断能不能切
bool IngredientRuleManager::canChop(const Ingredient& ingredient)
{
    if (ingredient.getType() == IngredientType::meat) //肉不切
        return 0;
    else {
        if (ingredient.getState() == IngredientState::raw) //生的土豆和蔬菜要切
            return 1;
        else
            return 0;
    }
}

//判断能不能煮
bool IngredientRuleManager::canCook(const Ingredient& ingredient)
{
    return (ingredient.getType() == IngredientType::potato &&
            ingredient.getState() == IngredientState::chopped) ||
           (ingredient.getType() == IngredientType::meat &&
            ingredient.getState() == IngredientState::raw);
}

//判断能不能摆盘
bool IngredientRuleManager::canPlate(const Ingredient& ingredient)
{
    //烧糊的不能摆盘，土豆，肉和蔬菜符合对应状态则可以摆盘
    if (ingredient.getState() == IngredientState::mashed)
        return ingredient.getType() == IngredientType::potato;
    if (ingredient.getState() == IngredientState::burnt)
        return false;
    if (ingredient.getType() == IngredientType::potato && ingredient.getState() == IngredientState::cooked)
        return true;
    if (ingredient.getType() == IngredientType::meat && ingredient.getState() == IngredientState::cooked)
        return true;
    if (ingredient.getType() == IngredientType::vegetable && ingredient.getState() == IngredientState::chopped)
        return true;
    return false;
}

void IngredientRuleManager::chop(Ingredient& ingredient)
{
    if (canChop(ingredient))
        ingredient.setState(IngredientState::chopped);
}

void IngredientRuleManager::cook(Ingredient& ingredient)
{
    if (canCook(ingredient))
        ingredient.setState(IngredientState::cooked);
}

void IngredientRuleManager::burnt(Ingredient& ingredient)
{
    if (ingredient.getState() == IngredientState::cooked)
        ingredient.setState(IngredientState::burnt);
}