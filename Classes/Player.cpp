#include "Player.h"
#include <utility>

Player::Player(int row, int col) : row(row), col(col) {}
int Player::getRow() const { return row; }
int Player::getCol() const { return col; }
bool Player::isEmpty() const { return !ingredient && !plate; }
const Ingredient* Player::getIngredient() const { return ingredient.get(); }
const Plate* Player::getPlate() const { return plate.get(); }

bool Player::move(int dr, int dc, const std::vector<std::string>& layout)
{
    // 每次只走相邻的一格，行号向下增加。
    if (!((dr == 0 && (dc == 1 || dc == -1)) ||
          (dc == 0 && (dr == 1 || dr == -1))))
        return false;
    const int r = row + dr;
    const int c = col + dc;
    if (r < 0 || r >= static_cast<int>(layout.size()) ||
        c < 0 || c >= static_cast<int>(layout[r].size()))
        return false;
    if (layout[r][c] != '.' && layout[r][c] != 'S')
        return false;
    row = r;
    col = c;
    return true;
}

bool Player::takeIngredient(const IngredientSource& source)
{
    if (!isEmpty())
        return false;
    ingredient = source.takeIngredient();
    return ingredient != nullptr;
}

bool Player::takeIngredient(WorkStation& station)
{
    if (!isEmpty())
        return false;
    ingredient = station.takeIngredient();
    return ingredient != nullptr;
}

bool Player::putIngredient(WorkStation& station)
{
    return ingredient && station.putIngredient(ingredient);
}

bool Player::takePlate(std::unique_ptr<Plate>& other)
{
    if (!isEmpty() || !other)
        return false;
    plate = std::move(other);
    return true;
}

bool Player::putPlate(std::unique_ptr<Plate>& other)
{
    if (!plate || other)
        return false;
    other = std::move(plate);
    return true;
}

bool Player::discard()
{
    if (ingredient)
    {
        ingredient.reset();
        return true;
    }
    if (!plate)
        return false;
    plate->clear();
    return true;
}
