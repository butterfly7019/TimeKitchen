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

    const LevelConfig workshop{
        180, 75,
        {"#######","#ICHPO#","#.....#","#..S..#","#..X..#","#######"},
        {
            {Recipe("土豆泥", {{Type::potato, State::mashed}}), 100, 30},
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 80, 10},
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
    layout = number == 4 && !saved.empty() ? saved : selected.layout;
    if (!findSpawn(layout, spawnRow, spawnCol))
    {
        state = GameState::menu;
        feedback = "地图必须为矩形，并且有且只有一个出生点 S";
        return;
    }

    level = number;
    target = selected.targetScore;
    remaining = selected.timeLimitSeconds;
    shiftTime = 25;
    kitchen.reset(new PlayerInteraction(spawnRow, spawnCol));

    if (coop)
    {
        const int steps[][2] = {{0,1},{0,-1},{1,0},{-1,0}};
        for (const auto& d : steps)
        {
            int r = spawnRow+d[0], c = spawnCol+d[1];
            if (layout[r][c] == '.') { kitchen->addPartner(r,c); break; }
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
    if (level == 4) return "土豆切熟后压泥。取料台和切配台定时互换";
    if (coop) return "共享工位和餐盘，队友可接手加工";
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
    if (state == GameState::editor) { edit(key); return; }
    if (state == GameState::menu)
    {
        if (key == 'B') coop = !coop;
        if (key == 'T') combo = !combo;
        if (key == 'L')
        {
            state = GameState::editor;
            draft = saved.empty() ? workshop.layout : saved;
            cursor = 8;
            anchor = -1;
            feedback.clear();
        }
        if (key == 'E') state = GameState::selectLevel;
        return;
    }
    if (state == GameState::selectLevel)
    {
        if (key >= '1' && key <= '4') start(key - '0');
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
    const std::string alt = "ijklfg789";
    auto at = alt.find(key);
    bool second = at != std::string::npos;
    if (second && !coop) return;
    if (second) key = "WASDEQ123"[at];
    int before = orders.getCompletedCount();
    feedback = kitchen->act(key, layout, orders, second);
    if (second) { std::replace(feedback.begin(),feedback.end(), 'E', 'F'); std::replace(feedback.begin(),feedback.end(), 'Q', 'G'); }
    if (coop && !feedback.empty()) feedback = (second ? "P2 " : "P1 ") + feedback;
    if (orders.getCompletedCount() > before && orders.getLastBonus())
        feedback += "  连单 +" + std::to_string(orders.getLastBonus());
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
    if (level == 4)
    {
        shiftTime -= dt;
        while (shiftTime <= 0)
        {
            for (auto& row : layout)
                for (auto& ch : row)
                    if (ch == 'C') ch = 'I';
                    else if (ch == 'I') ch = 'C';
            shiftTime += 25;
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
    std::string warning;
    if (first && !kitchen->getStove().getIsHeating())
        warning = level == 3 ? "左炉烧焦 " : "食材烧焦 ";
    if (second && !kitchen->getSecondStove().getIsHeating()) warning += "右炉烧焦 ";
    if (!warning.empty()) warning += "取回后按丢弃键 ";
    if (expired != orders.getExpiredCount()) warning += "订单已超时";
    if (!warning.empty()) feedback = warning;
    if (remaining <= 0 || allResolved()) state = GameState::result;
}

namespace
{
    // 与实际交互共用上、右、下、左优先级，避免工位被遮挡。
    bool playable(const std::vector<std::string>& grid)
    {
        if (grid.size()!=6) return false;
        std::string all;
        for (const auto& row : grid)
        {
            if (row.size()!=7) return false;
            all += row;
        }
        const std::string required = "SICHPOX";
        if (all.find_first_not_of(required+"#.") != std::string::npos) return false;
        for (char ch : required)
            if (std::count(all.begin(),all.end(),ch)!=1) return false;
        for (int i=0;i<42;++i)
            if ((i<7 || i>=35 || i%7==0 || i%7==6) && all[i]!='#') return false;
        std::vector<int> queue{static_cast<int>(all.find('S'))};
        std::string access;
        for (std::size_t i=0;i<queue.size();++i)
        {
            int k = queue[i];
            PlayerInteraction probe(k/7,k%7);
            access += probe.findAdjacentStation(grid).tile;
            for (int offset : {-7,1,7,-1})
                if (all[k+offset]=='.' && std::find(queue.begin(),queue.end(),k+offset)==queue.end())
                    queue.push_back(k+offset);
        }
        return queue.size()>=2 && queue.size()==1+static_cast<std::size_t>(std::count(all.begin(),all.end(),'.')) &&
               access.find_first_of("X")!=std::string::npos &&
               std::string("ICHPO").find_first_not_of(access)==std::string::npos;
    }
}

std::string GameManager::serialize() const
{
    std::string result;
    for (const auto& row : saved) result += row;
    return result;
}

bool GameManager::loadMap(const std::string& data)
{
    if (data.size()!=42) return false;
    std::vector<std::string> candidate;
    for (int row=0;row<6;++row) candidate.push_back(data.substr(row*7,7));
    if (!playable(candidate)) return false;
    saved = candidate;
    return true;
}

void GameManager::edit(char key)
{
    int r = cursor/7, c = cursor%7;
    if (key=='W' && r>1) cursor-=7;
    if (key=='S' && r<4) cursor+=7;
    if (key=='A' && c>1) --cursor;
    if (key=='D' && c<5) ++cursor;
    char& tile = draft[r][c];
    if (key=='E')
    {
        if (anchor<0) { anchor=cursor; feedback="移动到目标格，再按 E 交换"; }
        else
        {
            std::swap(tile,draft[anchor/7][anchor%7]);
            anchor=-1;
            feedback="已交换，按 V 保存或按 Y 试玩";
        }
    }
    if (key=='Q')
    {
        anchor=-1;
        if (tile=='.' || tile=='#') { tile=tile=='.'?'#':'.'; feedback="地形已更新"; }
        else feedback="只能在空地与墙之间切换";
    }
    if (key=='R') { draft=workshop.layout; anchor=-1; feedback="已恢复默认草稿，按 V 保存"; }
    if (key=='V' || key=='Y')
    {
        if (anchor>=0) { feedback="请先完成交换"; return; }
        if (!playable(draft)) { feedback="无法保存：检查通路、出生点和工位操作位置"; return; }
        saved=draft;
        feedback="已保存到本机，第四关使用此布局";
        if (key=='Y') start(4);
    }
}
