#pragma once
//判断操作是否合法
//potato:raw->chopped->cooked
//vegetable:raw->chopped
//meat:raw->cooked

#include "Ingredient.h"

class IngredientRuleManager
{
public:
    bool canChop(const Ingredient& ingredient);

    bool canCook(const Ingredient& ingredient);

    bool canPlate(const Ingredient& ingredient);

    void chop(Ingredient& ingredient);

    void cook(Ingredient& ingredient);

    void burnt(Ingredient& ingredient);
};