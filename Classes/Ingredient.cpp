#include "Ingredient.h"

//取当前食物
IngredientType Ingredient::getType()const {
	return type;
}

//取当前状态
IngredientState Ingredient::getState()const {
	return state;
}

//将食物改为特定状态
void Ingredient::setState(IngredientState state) {
	this->state = state;
}