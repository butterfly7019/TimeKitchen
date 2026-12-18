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
        float arrival;
        OrderConfig(const Recipe& dish, float seconds, int points, float at = 0)
            : recipe(dish), timeoutSeconds(seconds), reward(points), arrival(at) {}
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
            {Recipe("肉排", {{Type::meat, State::cooked}}), 105.0f, 20, 30.0f},
        },
    };

    // H、J 各自绑定一台炉子。订单按到达时刻升序排列。
    const Recipe hotDuo("双烤餐", {{Type::potato, State::cooked}, {Type::meat, State::cooked}});
    const LevelConfig kThirdLevel{
        140.0f, 80,
        {"#######", "#CHIJO#", "#.....#", "#..S..#", "#..P..#", "#######"},
        {
            {hotDuo, 95, 40},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 65, 20, 12},
            {hotDuo, 108, 40, 32},
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 60, 10, 55},
        },
    };

    const LevelConfig& configFor(int n)
    {
        return n == 3 ? kThirdLevel : (n == 2 ? kSecondLevel : kFirstLevel);
    }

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
    const auto& selected = configFor(number);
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
    nextOrder = 0;
    releaseOrders();
    feedback.clear();
    state = GameState::playing;
}

float GameManager::getNextOrderDelay() const
{
    const auto& cfg = configFor(level);
    if (nextOrder >= cfg.orders.size()) return -1;
    return remaining - (cfg.timeLimitSeconds - cfg.orders[nextOrder].arrival);
}

void GameManager::releaseOrders()
{
    const auto& list = configFor(level).orders;
    while (nextOrder < list.size() && getNextOrderDelay() <= 0)
    {
        const auto& spec = list[nextOrder++];
        orders.addOrder(Order(spec.recipe, spec.timeoutSeconds, spec.reward));
        feedback = "新订单：" + spec.recipe.getName();
    }
}

bool GameManager::allResolved() const
{
    return nextOrder == configFor(level).orders.size() && orders.getOrders().empty();
}

std::string GameManager::getGuide() const
{
    if (state != GameState::playing) return "";
    if (level == 3) return "土豆先切，肉直接烤。双炉错峰，先熟先装";
    if (level == 2) return "左上取料，左下切配，上方加热，右下装盘，右上交付";
    // 根据真实手持物和台面状态给提示，丢弃或取回后也能重新引导。
    bool active = false;
    for (const auto& o : orders.getOrders())
        if (o.getRecipe().getName() == "沙拉") active = true;
    if (!active) return "肉直接加热，土豆先切再加热。成熟后 3 秒内取出";
    const auto& player = kitchen->getPlayer();
    const auto& tray = kitchen->getPlate();
    const auto& items = tray.getIngredients();
    bool salad = items.size() == 1 && items[0]->getType() == IngredientType::vegetable;
    if (player.getPlate())
        return salad ? "⑤ 到最右侧出餐台按 E 交付沙拉" : "到装盘台按 E 放回餐盘";
    if (auto item = player.getIngredient())
    {
        if (item->getState() == IngredientState::burnt) return "已烧焦，按 Q 丢弃";
        if (item->getType() != IngredientType::vegetable) return "先处理手中食材，做沙拉请取 1 蔬菜";
        return item->getState() == IngredientState::raw ?
            "② 到切配台按 E 切菜" : "④ 到装盘台按 E 放入切好的菜";
    }
    if (salad) return "⑤ 在装盘台再按 E 端盘";
    if (!items.empty()) return "盘中已有其他食材，请先处理当前菜品";
    if (!kitchen->getBoard().isEmpty()) return "③ 在切配台按 E 取回食材";
    return "① 到最左侧取料台按 1 拿蔬菜";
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
        if (key >= '1' && key <= '3') start(key - '0');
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
    if (allResolved()) state = GameState::result;
}

void GameManager::update(float dt)
{
    if (state != GameState::playing || !(dt > 0)) return;
    dt = (std::min)(dt, remaining);
    const int expired = orders.getExpiredCount();
    const bool first = kitchen->getStove().getIsHeating();
    const bool second = kitchen->getSecondStove().getIsHeating();
    kitchen->update(dt);
    // 跨越到单时刻时分段计时，避免新单被扣掉到达之前的时间。
    while (dt > 0)
    {
        const float delay = getNextOrderDelay();
        if (delay < 0 || delay > dt)
        {
            orders.update(dt);
            remaining -= dt;
            releaseOrders();
            break;
        }
        orders.update(delay);
        remaining = configFor(level).timeLimitSeconds - configFor(level).orders[nextOrder].arrival;
        dt -= delay;
        releaseOrders();
    }
    std::string warning;
    if (first && !kitchen->getStove().getIsHeating())
        warning = level == 3 ? "左炉烧焦 " : "食材烧焦 ";
    if (second && !kitchen->getSecondStove().getIsHeating()) warning += "右炉烧焦 ";
    if (!warning.empty()) warning += "取回后按 Q 丢弃 ";
    if (expired != orders.getExpiredCount()) warning += "订单已超时";
    if (!warning.empty()) feedback = warning;
    if (remaining <= 0 || allResolved()) state = GameState::result;
}
