#include "GameManager.h"
#include <algorithm>
#include <string>
#include <vector>

#include "Recipe.h"

namespace
{
    struct OrderConfig
    {
        Recipe recipe;
        float timeoutSeconds;
        int reward;
    };

    struct LevelConfig
    {
        float timeLimitSeconds;
        int targetScore;
        std::vector<std::string> layout;
        std::vector<OrderConfig> orders;
    };

    using Type = IngredientType;
    using State = IngredientState;

    const LevelConfig kFirstLevel{
        180.0f,
        30,
        {
            "#######",
            "#ICHPO#",
            "#.....#",
            "#..S..#",
            "#.....#",
            "#######",
        },
        {
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 90.0f, 10},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 120.0f, 20},
            {Recipe("拼盘", {{Type::potato, State::cooked},
                             {Type::vegetable, State::chopped}}), 180.0f, 30},
        },
    };

    const LevelConfig kSecondLevel{
        150.0f,
        50,
        {
            "#######",
            "#I.H.O#",
            "#.....#",
            "#.#S#.#",
            "#C...P#",
            "#######",
        },
        {
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 90.0f, 10},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 120.0f, 20},
            {Recipe("拼盘", {{Type::potato, State::cooked},
                             {Type::vegetable, State::chopped}}), 150.0f, 30},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 140.0f, 20},
        },
    };

    bool findSpawn(const std::vector<std::string>& grid, int& row, int& col)
    {
        if (grid.empty() || grid.front().empty())
        {
            return false;
        }

        bool found = false;
        for (int r = 0; r < static_cast<int>(grid.size()); ++r)
        {
            if (grid[r].size() != grid.front().size())
            {
                return false;
            }

            for (int c = 0; c < static_cast<int>(grid[r].size()); ++c)
            {
                if (grid[r][c] != 'S')
                {
                    continue;
                }
                if (found)
                {
                    return false;
                }

                row = r;
                col = c;
                found = true;
            }
        }
        return found;
    }
}  // namespace

void GameManager::start(int number)
{
    const auto& selected = number == 2 ? kSecondLevel : kFirstLevel;
    int spawnRow = 0;
    int spawnCol = 0;
    if (!findSpawn(selected.layout, spawnRow, spawnCol))
    {
        state = GameState::menu;
        feedback = "地图必须为矩形，并且有且只有一个出生点 S";
        return;
    }

    level = number;
    target = selected.targetScore;
    remaining = selected.timeLimitSeconds;
    layout = selected.layout;
    kitchen.reset(new PlayerInteraction(spawnRow, spawnCol));

    orders.reset();
    for (const auto& config : selected.orders)
    {
        orders.addOrder(Order(config.recipe, config.timeoutSeconds, config.reward));
    }

    feedback = level == 2 ? "左上取料，左下切配，中间加热，右下装盘，右上出餐" : "先试做沙拉：取蔬菜、切配、装盘、出餐";
    state = GameState::playing;
}

void GameManager::handleKey(char key)
{
    if (key == 'M')
    {
        feedback.clear();
        state = GameState::menu;
        return;
    }
    if (state == GameState::menu)
    {
        if (key == 'E') state = GameState::selectLevel;
        return;
    }
    if (state == GameState::selectLevel)
    {
        if (key == '1' || key == '2') start(key - '0');
        return;
    }
    if (key == 'R') { start(level); return; }
    if (state == GameState::result) return;
    if (key == 'P')
    {
        state = state == GameState::playing ? GameState::paused : GameState::playing;
        return;
    }
    if (state != GameState::playing) return;
    feedback = kitchen->act(key, layout, orders);
    if (orders.getOrders().empty()) state = GameState::result;
}

void GameManager::update(float dt)
{
    if (state != GameState::playing || !(dt > 0)) return;
    dt = (std::min)(dt, remaining);
    remaining -= dt;
    int expired = orders.getExpiredCount();
    const auto& stove = kitchen->getStove();
    bool heating = stove.getIsHeating();
    orders.update(dt);
    kitchen->update(dt);
    bool burnt = heating && !stove.getIsHeating();
    if (expired != orders.getExpiredCount() || burnt)
    {
        feedback = burnt ? "食材已烧焦，取回后按 Q 丢弃 " : "";
        if (expired != orders.getExpiredCount()) feedback += "订单已超时";
    }
    if (remaining <= 0 || orders.getOrders().empty()) state = GameState::result;
}
