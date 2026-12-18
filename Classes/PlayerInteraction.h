#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Player.h"
#include "ChoppingStation.h"
#include "CookingStation.h"
#include "PlatingStation.h"
#include "DeliveryStation.h"

// 记录选中工位的坐标和类型，供按键交互与界面高亮共用。
struct StationTarget
{
    int row;
    int col;
    char tile;
};

// 每局拥有一套独立的玩家、工位和餐盘。
class PlayerInteraction
{
private:
    Player player;
    IngredientRuleManager rules;
    ChoppingStation board;
    CookingStation stove;
    CookingStation secondStove;
    PlatingStation table;
    DeliveryStation output;
    std::unique_ptr<Plate> plate{new Plate};
    std::string processAt(WorkStation& station, bool heating);

public:
    PlayerInteraction(int spawnRow, int spawnCol)
        : player(spawnRow, spawnCol) {}

    // 未找到相邻工位时，返回 {-1, -1, '\0'}。
    StationTarget findAdjacentStation(
        const std::vector<std::string>& layout) const;

    const Player& getPlayer() const { return player; }
    const Plate& getPlate() const { return plate ? *plate : *player.getPlate(); }
    const ChoppingStation& getBoard() const { return board; }
    const CookingStation& getStove() const { return stove; }
    const CookingStation& getSecondStove() const { return secondStove; }
    void update(float dt)
    {
        stove.update(dt, rules);
        secondStove.update(dt, rules);
    }
    std::string act(char key, const std::vector<std::string>& layout, OrderManager& orders);
};
