#include "GameManager.h"
#include <algorithm>
#include <string>
#include <vector>

#include "Recipe.h"
#include "MapValidator.h"

namespace
{
    constexpr float kShiftInterval = 25.0f;

    struct OrderConfig
    {
        Recipe recipe;
        float timeoutSeconds;
        int reward;
        float arrival;
        OrderKind kind;
        OrderConfig(const Recipe& dish, float seconds, int points, float at = 0,
                    OrderKind kind = OrderKind::normal)
            : recipe(dish), timeoutSeconds(seconds), reward(points), arrival(at), kind(kind) {}
    };

    struct LevelConfig
    {
        const char* name;
        float timeLimitSeconds;
        int targetScore;
        int plateCount;
        float washSeconds;
        std::vector<std::string> layout;
        std::vector<OrderConfig> orders;
    };

    using Type = IngredientType;
    using State = IngredientState;

    const LevelConfig kFirstLevel{
        "街角小店",
        180.0f,
        30, 2, 3.0f,
        {
            "##########",
            "#I.C..H..#",
            "#........#",
            "#..BBBB..#",
            "#..BBBB..#",
            "#........#",
            "#WS...P.O#",
            "##########",
        },
        {
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 90.0f, 10},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 120.0f, 20},
            {Recipe("拼盘", {{Type::potato, State::cooked},
                             {Type::vegetable, State::chopped}}), 180.0f, 30},
        },
    };

    const LevelConfig kSecondLevel{
        "繁忙餐厅",
        150.0f,
        50, 2, 4.0f,
        {
            "###########",
            "#I...H...O#",
            "#.........#",
            "#.S.......#",
            "#..BBBBB..#",
            "#.........#",
            "#.........#",
            "#C...W...P#",
            "###########",
        },
        {
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 90.0f, 10, 0, OrderKind::rush},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 120.0f, 20},
            {Recipe("拼盘", {{Type::potato, State::cooked},
                             {Type::vegetable, State::chopped}}), 150.0f, 30},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 105.0f, 20, 30.0f},
        },
    };

    // H、J 各自绑定一台炉子。订单按到达时刻升序排列。
    const Recipe hotDuo("双烤餐", {{Type::potato, State::cooked}, {Type::meat, State::cooked}});
    const LevelConfig kThirdLevel{
        "双炉晚宴",
        140.0f, 80, 3, 4.0f,
        {
            "############",
            "#.H..I...J.#",
            "#..........#",
            "#....B.....#",
            "#C...B....P#",
            "#....B.....#",
            "#....S.....#",
            "#W........O#",
            "############",
        },
        {
            {hotDuo, 95, 40},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 65, 20, 12},
            {hotDuo, 108, 40, 32, OrderKind::vip},
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 60, 10, 55},
        },
    };

    const LevelConfig workshop{
        "流动厨房",
        180, 75, 2, 5.0f,
        {
            "############",
            "#I........C#",
            "#..........#",
            "#.BBB......#",
            "#....H....W#",
            "#..S.......#",
            "#......BBB.#",
            "#X.........#",
            "#.....P...O#",
            "############",
        },
        {
            {Recipe("土豆泥", {{Type::potato, State::mashed}}), 100, 30, 0, OrderKind::vip},
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 80, 10, 0, OrderKind::rush},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 100, 20, 15},
            {Recipe("肉排配薯泥", {{Type::meat, State::cooked},
                                    {Type::potato, State::mashed}}), 145, 50, 35}
        }
    };

    const LevelConfig& configFor(int n)
    {
        if (n == 4) return workshop;
        return n == 3 ? kThirdLevel : (n == 2 ? kSecondLevel : kFirstLevel);
    }

}  // namespace

KitchenMap GameManager::levelMap(int number) const
{
    if (number == 4 && !saved.empty()) return saved;
    return KitchenMap(configFor(number).layout);
}

LevelSummary GameManager::levelSummary(int number) const
{
    const auto& cfg = configFor(number);
    const auto map = levelMap(number);
    return {cfg.name, map.rows(), map.cols(), static_cast<int>(cfg.timeLimitSeconds),
            cfg.targetScore, number == 4 && !saved.empty()};
}

void GameManager::start(int number, bool useDefault)
{
    const auto& selected = configFor(number);
    layout = useDefault ? KitchenMap(selected.layout) : levelMap(number);
    const auto error = MapValidator::check(layout, number);
    if (!error.empty())
    {
        state = GameState::menu;
        feedback = error;
        return;
    }
    const int spawn = layout.spawnIndex();
    const int spawnRow = layout.rowOf(spawn);
    const int spawnCol = layout.colOf(spawn);

    level = number;
    playingDefaultMap = useDefault;
    target = selected.targetScore;
    remaining = selected.timeLimitSeconds;
    shiftTime = kShiftInterval;
    kitchen.reset(new PlayerInteraction(spawnRow, spawnCol, selected.plateCount, selected.washSeconds));

    if (coop)
    {
        const int steps[][2] = {{0,1},{0,-1},{1,0},{-1,0}};
        for (const auto& d : steps)
        {
            int r = spawnRow+d[0], c = spawnCol+d[1];
            if (layout.isWalkable(r, c)) { kitchen->addPartner(r,c); break; }
        }
    }
    orders.reset();
    orders.setCombo(combo);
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
        orders.addOrder(Order(spec.recipe, spec.timeoutSeconds, spec.reward, spec.kind));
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
    const auto& plates = kitchen->getPlates();
    if (!plates.canPlate() && !kitchen->getPlayer().getPlate())
    {
        if (plates.getWasher().isBusy()) return "洗碗中，可先准备下一份食材";
        if (plates.getDirtyCount()) return "净盘用完了，到洗碗台按 E 开始清洗";
    }
    if (level == 4) return "土豆切熟后压泥。取料台和切配台定时互换";
    if (coop && layout.hasCounters()) return "共享备餐台：靠近同一格，P1 空格 / P2 回车存取食材";
    if (coop) return "共享工位和餐盘，队友可接手加工";
    if (level == 3) return "左侧切配，上方双炉，中央备餐台可左右交接，右侧装盘";
    if (level == 2) return "左上取料，左下切配，横台上下可交接，右下装盘，右上出餐";
    // 根据真实手持物和台面状态给提示，丢弃或取回后也能重新引导。
    bool active = false;
    for (const auto& o : orders.getOrders())
        if (o.getRecipe().getName() == "沙拉") active = true;
    if (!active) return "肉直接加热，土豆先切再加热。成熟后 3 秒内取出";
    const auto& player = kitchen->getPlayer();
    const Plate* tray = player.getPlate() ? player.getPlate() : plates.getTablePlate();
    const bool salad = tray && tray->getIngredientCount() == 1 &&
        tray->getIngredients().front()->getType() == IngredientType::vegetable;
    if (player.getPlate())
        return salad ? "⑤ 到右下方出餐台按 E 交付沙拉" : "到装盘台按 E 放回餐盘";
    if (auto item = player.getIngredient())
    {
        if (item->getState() == IngredientState::burnt) return "已烧焦，按 Q 丢弃";
        if (item->getType() != IngredientType::vegetable) return "先处理手中食材，做沙拉请取 1 蔬菜";
        return item->getState() == IngredientState::raw ?
            "② 到切配台按 E 切菜" : "④ 到装盘台按 E 放入切好的菜";
    }
    if (salad) return "⑤ 在装盘台再按 E 端盘";
    if (tray && tray->getIngredientCount()) return "盘中已有其他食材，请先处理当前菜品";
    if (!kitchen->getBoard().isEmpty()) return "③ 在切配台按 E 取回食材";
    return "① 到左上方取料台按 1 拿蔬菜";
}

void GameManager::handleKey(char key)
{
    if (key == 'M')
    {
        feedback.clear();
        state = GameState::menu;
        return;
    }
    if (state == GameState::editor) { edit(key); return; }
    if (state == GameState::menu)
    {
        if (key == 'B') coop = !coop;
        if (key == 'T') combo = !combo;
        if (key == 'L')
        {
            state = GameState::editor;
            draft = levelMap(4);
            cursor = draft.index(1, 1);
            anchor = -1;
            feedback.clear();
        }
        if (key == 'E') state = GameState::selectLevel;
        return;
    }
    if (state == GameState::selectLevel)
    {
        if (key >= '1' && key <= '4') start(key - '0');
        // 保留自定义存档，允许单独体验默认第四关。
        else if (key == '5' && !saved.empty()) start(4, true);
        return;
    }
    if (key == 'R') { start(level, playingDefaultMap); return; }
    if (state == GameState::result) return;
    if (key == 'P')
    {
        state = state == GameState::playing ? GameState::paused : GameState::playing;
        return;
    }
    if (state != GameState::playing) return;
    // 使用空格和回车区分两位玩家的备餐操作。
    if ((key == ' ' || key == '\r') && !layout.hasCounters()) return;
    const std::string alt = "ijklfg789\r";
    auto at = alt.find(key);
    bool second = at != std::string::npos;
    if (second && !coop) return;
    if (second) key = "WASDEQ123 "[at];
    int before = orders.getCompletedCount();
    feedback = kitchen->act(key, layout, orders, second);
    if (second) { std::replace(feedback.begin(),feedback.end(), 'E', 'F'); std::replace(feedback.begin(),feedback.end(), 'Q', 'G'); }
    if (coop && !feedback.empty()) feedback = (second ? "P2 " : "P1 ") + feedback;
    if (orders.getCompletedCount() > before)
    {
        if (orders.getLastSpecialBonus())
            feedback += "  特殊单 +" + std::to_string(orders.getLastSpecialBonus());
        if (orders.getLastBonus())
            feedback += "  连单 +" + std::to_string(orders.getLastBonus());
    }
    if (allResolved()) state = GameState::result;
}

void GameManager::update(float dt)
{
    if (state != GameState::playing || !(dt > 0)) return;
    dt = (std::min)(dt, remaining);
    const int expired = orders.getExpiredCount();
    const bool first = kitchen->getStove().getIsHeating();
    const bool second = kitchen->getSecondStove().getIsHeating();
    const bool washed = kitchen->update(dt);
    if (level == 4)
    {
        shiftTime -= dt;
        while (shiftTime <= 0)
        {
            layout.shiftStations();
            shiftTime += kShiftInterval;
            feedback = "取料和切配已换位，食材随台移动";
        }
    }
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
    const bool firstBurnt = first && !kitchen->getStove().getIsHeating();
    const bool secondBurnt = second && !kitchen->getSecondStove().getIsHeating();
    std::string warning = washed ? "餐盘洗净，已归还装盘台 " : "";
    if (firstBurnt) warning += level == 3 ? "左炉烧焦 " : "食材烧焦 ";
    if (secondBurnt) warning += "右炉烧焦 ";
    if (firstBurnt || secondBurnt) warning += "取回后按丢弃键 ";
    if (expired != orders.getExpiredCount()) warning += "订单已超时";
    if (!warning.empty()) feedback = warning;
    if (remaining <= 0 || allResolved()) state = GameState::result;
}

std::string GameManager::serialize() const
{
    return saved.serialize();
}

bool GameManager::loadMap(const std::string& data)
{
    auto candidate = KitchenMap::decode(data);
    // 旧版存档没有洗碗台，优先利用下方空地，并重新检查所有工位。
    if (data.find('W') == std::string::npos && data.compare(0, 4, "TK3:") != 0)
    {
        candidate = MapValidator::upgradeWorkshop(candidate);
    }
    if (!MapValidator::check(candidate, 4).empty())
    {
        return false;
    }
    saved = candidate;
    return true;
}

void GameManager::edit(char key)
{
    const int row = draft.rowOf(cursor);
    const int col = draft.colOf(cursor);
    if (key == 'W' && row > 1) cursor -= draft.cols();
    if (key == 'S' && row < draft.rows() - 2) cursor += draft.cols();
    if (key == 'A' && col > 1) --cursor;
    if (key == 'D' && col < draft.cols() - 2) ++cursor;

    if (key == 'E')
    {
        if (anchor < 0)
        {
            anchor = cursor;
            feedback = "移动到目标格后按 E 交换";
            return;
        }
        draft.swapTiles(cursor, anchor);
        anchor = -1;
        feedback = "已交换，按 V 保存或 Y 试玩";
    }
    if (key == 'Q')
    {
        anchor = -1;
        feedback = draft.toggleWall(cursor) ? "墙体已更新" : "只能在空地与墙之间切换";
    }
    if (key == 'R' || key == '1' || key == '2')
    {
        // 切换模板只替换草稿，确认保存前不覆盖已有存档。
        if (key == '1')
        {
            draft = KitchenMap({"#######", "#ICHPO#", "#.....#", "#..S..#", "#W.X..#", "#######"});
        }
        else if (key == '2')
        {
            draft = KitchenMap({"##########", "#I.C..H..#", "#........#", "#..####..#",
                                "#..####..#", "#........#", "#WS.X.P.O#", "##########"});
        }
        else
        {
            draft = KitchenMap(workshop.layout);
        }
        cursor = draft.index(1, 1);
        anchor = -1;
        feedback = "已切换草稿，按 V 保存";
    }
    if (key == 'V' || key == 'Y')
    {
        if (anchor >= 0)
        {
            feedback = "请先完成交换";
            return;
        }
        feedback = MapValidator::check(draft, 4);
        if (!feedback.empty())
        {
            return;
        }
        saved = draft;
        feedback = "已保存到本机，第四关使用此布局";
        if (key == 'Y') start(4);
    }
}
