#pragma once
//描述食物的特点
#include <iostream>

//三种不同的食物
enum class IngredientType
{
	potato,
	vegetable,
	meat
};

//食物的三种状态
enum class IngredientState
{
	raw,
	chopped,
	cooked,
	burnt
};

class Ingredient
{
private:
	IngredientType type;
	IngredientState state;
public:
	Ingredient(IngredientType type) :type(type), state(IngredientState::raw) {}//构造函数

	IngredientType getType() const;
	IngredientState getState() const;

	void setState(IngredientState state);

};

