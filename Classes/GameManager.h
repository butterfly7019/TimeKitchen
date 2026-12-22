#pragma once
#include "KitchenMap.h"
#include "LevelMechanic.h"
#include "GameStatistics.h"
#include "PlayerInteraction.h"

enum class GameState { menu, editor, selectLevel, playing, paused, result };

// 选关界面只读取摘要，不单独维护地图尺寸、时间和目标分数。
struct LevelSummary
{
    std::string name;
    int rows;
    int cols;
    int seconds;
    int target;
    bool custom;
};

class GameManager
{
private:
    GameState state = GameState::menu;
    int level = 1;
    bool playingDefaultMap = false;
    int target = 0;
    float remaining = 0;
    KitchenMap layout;
    std::unique_ptr<PlayerInteraction> kitchen;
    OrderManager orders;
    GameStatistics statistics;
    bool tutorial = false;
    std::string feedback;
    std::size_t nextOrder = 0;
    bool coop = false, combo = true;
    std::unique_ptr<LevelMechanic> mechanic;
    int cursor = 0, anchor = -1;
    KitchenMap saved, draft;
    bool pendingSave = false;
    KitchenMap levelMap(int number) const;
    void edit(char key);
    void start(int number, bool useDefault = false);
    void releaseOrders();
    bool allResolved() const;

public:
    const GameStatistics& getStatistics() const { return statistics; }
    bool inTutorial() const { return tutorial; }
    int tutorialStep() const;
    char tutorialTarget() const;
    bool isCoop() const { return coop; }
    bool hasCombo() const { return combo; }
    float getShiftTime() const { return mechanic ? mechanic->secondsToShift() : 0.f; }
    int getCursor() const { return cursor; }
    int getAnchor() const { return anchor; }
    const KitchenMap& getDraft() const { return draft; }
    std::string serialize() const;
    bool hasPendingSave() const { return pendingSave; }
    void finishSave(bool success);
    bool loadMap(const std::string& data);
    float getNextOrderDelay() const;
    std::string getGuide() const;
    void handleKey(char key);
    void update(float dt);
    GameState getState() const { return state; }
    LevelSummary levelSummary(int number) const;
    int getLevel() const { return level; }
    bool isCustomLevel() const { return level == 4 && !playingDefaultMap && !saved.empty(); }
    int getTarget() const { return target; }
    float getRemainingTime() const { return remaining; }
    const KitchenMap& getLayout() const { return layout; }
    const PlayerInteraction& getKitchen() const { return *kitchen; }
    const OrderManager& getOrders() const { return orders; }
    const std::string& getFeedback() const { return feedback; }
};
