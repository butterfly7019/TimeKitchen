#include "PlateManager.h"

#include <utility>
#include "Player.h"

bool WashingStation::start(std::unique_ptr<Plate>& dirty)
{
    if (isBusy() || !dirty)
    {
        return false;
    }
    current = std::move(dirty);
    remaining = duration;
    return true;
}

std::unique_ptr<Plate> WashingStation::update(float dt)
{
    if (!isBusy() || dt <= 0.0f)
    {
        return nullptr;
    }
    remaining -= dt;
    if (remaining > 0.0f)
    {
        return nullptr;
    }
    remaining = 0.0f;
    return std::move(current);
}

PlateManager::PlateManager(int count, float seconds) : washer(seconds)
{
    for (int i = 0; i < count; ++i)
    {
        clean.push(std::unique_ptr<Plate>(new Plate));
    }
}

bool PlateManager::serve(Player& player)
{
    if (table)
    {
        return player.takePlate(table);
    }
    if (clean.empty() || !player.takePlate(clean.front()))
    {
        return false;
    }
    clean.pop();
    return true;
}

bool PlateManager::putBack(Player& player)
{
    if (!player.getPlate())
    {
        return false;
    }
    // 空盘直接回库，不占用正在拼菜的台面。
    if (player.getPlate()->getIngredientCount() == 0)
    {
        std::unique_ptr<Plate> empty;
        player.putPlate(empty);
        clean.push(std::move(empty));
        return true;
    }
    return player.putPlate(table);
}

void PlateManager::addFood(std::unique_ptr<Ingredient>& item)
{
    if (!item || !canPlate())
    {
        return;
    }
    if (!table)
    {
        table = std::move(clean.front());
        clean.pop();
    }
    table->addIngredient(item);
}

void PlateManager::returnDirty(std::unique_ptr<Plate> plate)
{
    if (plate)
    {
        plate->clear();
        dirty.push(std::move(plate));
    }
}

WashResult PlateManager::startWashing()
{
    if (washer.isBusy())
    {
        return WashResult::busy;
    }
    if (dirty.empty())
    {
        return WashResult::noDirtyPlate;
    }
    washer.start(dirty.front());
    dirty.pop();
    return WashResult::started;
}

bool PlateManager::update(float dt)
{
    auto washed = washer.update(dt);
    if (!washed)
    {
        return false;
    }
    clean.push(std::move(washed));
    return true;
}
