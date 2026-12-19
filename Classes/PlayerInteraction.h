#pragma once
#include <memory>
#include <string>
#include <map>
#include <utility>
#include "PrepCounter.h"
#include "PlateManager.h"

#include "Player.h"
#include "ChoppingStation.h"
#include "CookingStation.h"
#include "PlatingStation.h"
#include "DeliveryStation.h"

// 每局独立管理玩家、工位和餐盘。
class PlayerInteraction
{
private:
    Player first;
    std::unique_ptr<Player> partner;
    IngredientRuleManager rules;
    ChoppingStation board;
    CookingStation stove;
    CookingStation secondStove;
    PlatingStation table;
    DeliveryStation output;
    // 两名玩家共用同一组台面，重开时随本局交互对象一起释放。
    std::map<std::pair<int, int>, PrepCounter> counters;
    std::string useCounter(Player& player, const StationTarget& target);
    PlateManager plates;
    std::string processAt(Player& player, WorkStation& station, bool heating);

public:
    PlayerInteraction(int spawnRow, int spawnCol, int plateCount, float washSeconds)
        : first(spawnRow, spawnCol), plates(plateCount, washSeconds) {}
    void addPartner(int row, int col) { partner.reset(new Player(row,col)); }
    const Player* getPartner() const { return partner.get(); }

    // 未找到相邻工位时，返回 {-1, -1, '\0'}。
    StationTarget findAdjacentStation(
        const KitchenMap& layout, bool second = false) const;

    const Ingredient* getCounterItem(int row, int col) const;
    const Player& getPlayer() const { return first; }
    const PlateManager& getPlates() const { return plates; }
    const ChoppingStation& getBoard() const { return board; }
    const CookingStation& getStove() const { return stove; }
    const CookingStation& getSecondStove() const { return secondStove; }
    bool update(float dt)
    {
        stove.update(dt, rules);
        secondStove.update(dt, rules);
        return plates.update(dt);
    }
    std::string act(char key, const KitchenMap& layout, OrderManager& orders, bool second = false);
};
