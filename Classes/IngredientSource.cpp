#include "IngredientSource.h"

IngredientSource::IngredientSource(IngredientType type) : type(type) {}
IngredientType IngredientSource::getType() const { return type; }

std::unique_ptr<Ingredient> IngredientSource::takeIngredient() const
{
    return std::unique_ptr<Ingredient>(new Ingredient(type));
}
