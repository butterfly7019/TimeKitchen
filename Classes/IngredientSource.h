#pragma once
#include <memory>
#include "Ingredient.h"

class IngredientSource
{
private:
    IngredientType type;

public:
    explicit IngredientSource(IngredientType type);
    IngredientType getType() const;
    std::unique_ptr<Ingredient> takeIngredient() const;
};
