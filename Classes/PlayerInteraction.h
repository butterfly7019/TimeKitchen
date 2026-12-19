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
    Player first;
    std::unique_ptr<Player> partner;
    IngredientRuleManager rules;
    ChoppingStation board;
    CookingStation stove;
    CookingStation secondStove;
    PlatingStation table;
    DeliveryStation output;
    std::unique_ptr<Plate> plate{new Plate};
    std::string processAt(Player& player, WorkStation& station, bool heating);

public:
    PlayerInteraction(int spawnRow, int spawnCol)
        : first(spawnRow, spawnCol) {}
    void addPartner(int row, int col) { partner.reset(new Player(row,col)); }
    const Player* getPartner() const { return partner.get(); }

    // 未找到相邻工位时，返回 {-1, -1, '\0'}。
    StationTarget findAdjacentStation(
        const std::vector<std::string>& layout, bool second = false) const;

    const Player& getPlayer() const { return first; }
    const Plate& getPlate() const { return plate ? *plate : (first.getPlate() ? *first.getPlate() : *partner->getPlate()); }
    const ChoppingStation& getBoard() const { return board; }
    const CookingStation& getStove() const { return stove; }
    const CookingStation& getSecondStove() const { return secondStove; }
    void update(float dt)
    {
        stove.update(dt, rules);
        secondStove.update(dt, rules);
    }
    std::string act(char key, const std::vector<std::string>& layout, OrderManager& orders, bool second = false);
};
