#pragma once
#include "PlayerInteraction.h"

enum class GameState { menu, selectLevel, playing, paused, result };

class GameManager
{
private:
    GameState state = GameState::menu;
    int level = 1;
    int target = 0;
    float remaining = 0;
    std::vector<std::string> layout;
    std::unique_ptr<PlayerInteraction> kitchen;
    OrderManager orders;
    std::string feedback;
    std::size_t nextOrder = 0;
    void start(int number);
    void releaseOrders();
    bool allResolved() const;

public:
    float getNextOrderDelay() const;
    std::string getGuide() const;
    void handleKey(char key);
    void update(float dt);
    GameState getState() const { return state; }
    int getLevel() const { return level; }
    int getTarget() const { return target; }
    float getRemainingTime() const { return remaining; }
    const std::vector<std::string>& getLayout() const { return layout; }
    const PlayerInteraction& getKitchen() const { return *kitchen; }
    const OrderManager& getOrders() const { return orders; }
    const std::string& getFeedback() const { return feedback; }
};
