#pragma once
#include "KitchenMap.h"
#include "IngredientSource.h"
#include "WorkStation.h"
#include "Plate.h"

class Player
{
private:
    int row;
    int col;
    std::unique_ptr<Ingredient> ingredient;
    std::unique_ptr<Plate> plate;

public:
    Player(int row, int col);
    int getRow() const;
    int getCol() const;
    bool move(int dr, int dc, const KitchenMap& layout);
    bool isEmpty() const;
    const Ingredient* getIngredient() const;
    const Plate* getPlate() const;
    bool takeIngredient(const IngredientSource& source);
    bool takeIngredient(WorkStation& station);
    bool putIngredient(WorkStation& station);
    bool takePlate(std::unique_ptr<Plate>& other);
    bool putPlate(std::unique_ptr<Plate>& other);
    bool mashPotato()
    {
        if (!ingredient || ingredient->getType() != IngredientType::potato ||
            ingredient->getState() != IngredientState::cooked) return false;
        ingredient->setState(IngredientState::mashed);
        return true;
    }
    bool discard();
};
