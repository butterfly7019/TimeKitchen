#pragma once
#include "Player.h"
#include "ChoppingStation.h"
#include "CookingStation.h"
#include "PlatingStation.h"
#include "DeliveryStation.h"

// 每局拥有一套独立的玩家、工位和餐盘。
class PlayerInteraction
{
private:
    Player player{3, 3};
    IngredientRuleManager rules;
    ChoppingStation board;
    CookingStation stove;
    PlatingStation table;
    DeliveryStation output;
    std::unique_ptr<Plate> plate{new Plate};
    std::string processAt(WorkStation& station, bool heating);

public:
    const Player& getPlayer() const { return player; }
    const Plate& getPlate() const { return plate ? *plate : *player.getPlate(); }
    const ChoppingStation& getBoard() const { return board; }
    const CookingStation& getStove() const { return stove; }
    void update(float dt) { stove.update(dt, rules); }
    std::string act(char key, const std::vector<std::string>& layout, OrderManager& orders);
};
