#pragma once

#include <memory>
#include <queue>

#include "Plate.h"

class Player;

// 洗碗台只持有正在清洗的一只餐盘，完成后交还库存。
class WashingStation
{
public:
    explicit WashingStation(float seconds) : duration(seconds) {}
    bool isBusy() const { return current != nullptr; }
    float getDuration() const { return duration; }
    float getRemaining() const { return remaining; }
    bool start(std::unique_ptr<Plate>& dirty);
    std::unique_ptr<Plate> update(float dt);

private:
    const float duration;
    float remaining = 0.0f;
    std::unique_ptr<Plate> current;
};

enum class WashResult { started, busy, noDirtyPlate };

// 餐盘状态由持有者决定，避免额外状态字段与实际库存不一致。
class PlateManager
{
public:
    PlateManager(int count, float seconds);
    int getCleanCount() const { return static_cast<int>(clean.size()); }
    int getDirtyCount() const { return static_cast<int>(dirty.size()); }
    const WashingStation& getWasher() const { return washer; }
    const Plate* getTablePlate() const { return table.get(); }
    bool canPlate() const { return table || !clean.empty(); }
    bool serve(Player& player);
    bool putBack(Player& player);
    void addFood(std::unique_ptr<Ingredient>& item);
    void returnDirty(std::unique_ptr<Plate> plate);
    WashResult startWashing();
    bool update(float dt);

private:
    std::queue<std::unique_ptr<Plate>> clean;
    std::queue<std::unique_ptr<Plate>> dirty;
    std::unique_ptr<Plate> table;
    WashingStation washer;
};
