#pragma once
#include "KitchenMap.h"
#include "PlayerInteraction.h"

enum class GameState { menu, editor, selectLevel, playing, paused, result };

class GameManager
{
private:
    GameState state = GameState::menu;
    int level = 1;
    int target = 0;
    float remaining = 0;
    KitchenMap layout;
    std::unique_ptr<PlayerInteraction> kitchen;
    OrderManager orders;
    std::string feedback;
    std::size_t nextOrder = 0;
    bool coop = false, combo = true;
    float shiftTime = 0.0f;
    int cursor = 0, anchor = -1;
    KitchenMap saved, draft;
    void edit(char key);
    void start(int number);
    void releaseOrders();
    bool allResolved() const;

public:
    bool isCoop() const { return coop; }
    bool hasCombo() const { return combo; }
    float getShiftTime() const { return shiftTime; }
    int getCursor() const { return cursor; }
    int getAnchor() const { return anchor; }
    const KitchenMap& getDraft() const { return draft; }
    std::string serialize() const;
    bool loadMap(const std::string& data);
    float getNextOrderDelay() const;
    std::string getGuide() const;
    void handleKey(char key);
    void update(float dt);
    GameState getState() const { return state; }
    int getLevel() const { return level; }
    int getTarget() const { return target; }
    float getRemainingTime() const { return remaining; }
    const KitchenMap& getLayout() const { return layout; }
    const PlayerInteraction& getKitchen() const { return *kitchen; }
    const OrderManager& getOrders() const { return orders; }
    const std::string& getFeedback() const { return feedback; }
};
