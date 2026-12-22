#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "GameManager.h"
#include "MapValidator.h"

#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << __LINE__ << ": " #condition; return 1; } } while (false)

int main(int argc, char** argv)
{
    if (argc < 2) return 2;
    const std::string scenario = argv[1];
    if (argc != (scenario == "flow" ? 4 : 2)) return 2;
    GameManager game;
    const auto press = [&game](const std::string& keys) {
        for (char key : keys)
        {
            game.handleKey(key);
            if (game.getState() != GameState::playing && game.getState() != GameState::paused &&
                game.getState() != GameState::result) continue;

            // 操作后逐项核对所有权，避免中间步骤丢盘或重复发盘。
            const auto& kitchen = game.getKitchen();
            const auto& pool = kitchen.getPlates();
            const auto* partner = kitchen.getPartner();
            const int total = pool.getCleanCount() + pool.getDirtyCount() +
                pool.getWasher().isBusy() + (pool.getTablePlate() != nullptr) +
                (kitchen.getPlayer().getPlate() != nullptr) + (partner && partner->getPlate());
            if (total != (game.getLevel() == 3 ? 3 : 2))
            {
                throw std::logic_error("餐盘数量不守恒");
            }
        }
    };

    if (scenario == "flow")
    {
        const bool coop = std::string(argv[2]) == "2";
        const int level = std::stoi(argv[3]);
        if (coop) press("B");
        press("E" + std::to_string(level));
        CHECK(game.getState() == GameState::playing && game.isCoop() == coop && game.getLevel() == level);
        const float start = game.getRemainingTime();
        const auto timers = [&game]() {
            std::vector<float> values{game.getRemainingTime(), game.getShiftTime()};
            for (const auto& order : game.getOrders().getOrders())
                values.push_back(order.getRemainingTime());
            return values;
        };
        game.update(2);
        press("P");
        const auto paused = timers();
        game.update(20);
        CHECK(game.getState() == GameState::paused && paused.size() > 2 && timers() == paused);
        press("P");
        game.update(1);
        CHECK(game.getRemainingTime() == start - 3);
        press("R");
        CHECK(game.getRemainingTime() == start && game.getOrders().getScore() == 0);

        // 模拟无人操作直到结算，限制循环次数，防止计时回归导致测试挂起。
        for (int i = 0; i < start * 10 + 10 && game.getState() == GameState::playing; ++i)
            game.update(0.1f);
        CHECK(game.getState() == GameState::result);
        press("R");
        CHECK(game.getState() == GameState::playing && game.getRemainingTime() == start);
        press("M");
        CHECK(game.getState() == GameState::menu);
        return 0;
    }
    if (scenario == "lesson")
    {
        press("EU");
        CHECK(game.inTutorial() && game.tutorialStep() == 1 && game.tutorialTarget() == 'I');
        game.update(200);
        CHECK(game.getRemainingTime() == 180 && game.getOrders().getExpiredCount() == 0);
        press("WWWWA2");
        CHECK(game.getKitchen().getPlayer().isEmpty());
        press("1");
        CHECK(game.tutorialStep() == 2);
        press("DDE");
        CHECK(game.tutorialStep() == 3);
        press("E");
        CHECK(game.tutorialStep() == 4);
        press("ASSSDDDDE");
        CHECK(game.tutorialStep() == 5);
        press("E");
        CHECK(game.tutorialStep() == 6);
        press("DDE");
        CHECK(!game.inTutorial() && game.getState() == GameState::playing);
        CHECK(game.getOrders().getScore() == 0 && game.getStatistics().deliveries[0] == 0);
        CHECK(game.getKitchen().getPlates().getCleanCount() == 2);
        game.update(1);
        CHECK(game.getRemainingTime() == 179);
    }
    else if (scenario == "lesson_skip")
    {
        press("EUWWWWA1U");
        CHECK(!game.inTutorial() && game.getKitchen().getPlayer().isEmpty());
        press("MEUR");
        CHECK(!game.inTutorial() && game.getState() == GameState::playing);
        press("MBEU");
        CHECK(!game.inTutorial() && game.getState() == GameState::selectLevel);
    }
    else if (scenario == "lesson_pause")
    {
        press("EUWWWWA1P");
        game.update(300);
        press("P");
        CHECK(game.tutorialStep() == 2 && game.getRemainingTime() == 180);
        press("M");
        CHECK(!game.inTutorial() && game.getState() == GameState::menu);
    }
    else if (scenario == "rating")
    {
        CHECK(GameStatistics::rating(29, 30) == 0 && GameStatistics::rating(30, 30) == 1);
        CHECK(GameStatistics::rating(37, 30) == 1 && GameStatistics::rating(38, 30) == 2);
        CHECK(GameStatistics::rating(44, 30) == 2 && GameStatistics::rating(45, 30) == 3);
        CHECK(GameStatistics::rating(93, 75) == 1 && GameStatistics::rating(94, 75) == 2);
        CHECK(GameStatistics::rating(112, 75) == 2 && GameStatistics::rating(113, 75) == 3);
    }
    else if (scenario == "summary")
    {
        press("E1WWWWA1DDEEASSSDDDDEEDDE");
        press("WWWAAAAAAA2DDDDDE");
        game.update(5.1f);
        press("EDSSSAEEDDE");
        CHECK(game.getOrders().getScore() == 35 && game.getStatistics().bestStreak == 2);
        game.update(180);
        CHECK(game.getState() == GameState::result && game.getStatistics().bestStreak == 2);
        CHECK(game.getStatistics().deliveries[0] == 2 && game.getOrders().getExpiredCount() == 1);
        press("R");
        CHECK(game.getStatistics().bestStreak == 0 && game.getStatistics().deliveries[0] == 0);
    }
    else if (scenario == "three_stars")
    {
        // 两只盘都交付后，洗盘、煮土豆，再把切菜加入同一只盘。
        press("E1WWWWA1DDEEASSSDDDDEEDDEWWWAAAAAAA2DDDDDE");
        game.update(5.1f);
        press("EDSSSAEEDDEAAAAAAAE");
        game.update(3.1f);
        press("WWW3DDEEDDDE");
        game.update(5.1f);
        press("EDSSSAEAAAAWWWA1DDEEASSSDDDDEEDDE");
        CHECK(game.getState() == GameState::result);
        CHECK(game.getStatistics().bestStreak == 3 && game.getStatistics().deliveries[0] == 3);
        CHECK(GameStatistics::rating(game.getOrders().getScore(), game.getTarget()) == 3);
    }
    else if (scenario == "burn_count")
    {
        press("E1WWWWA2DDDDDE");
        game.update(9);
        game.update(5);
        CHECK(game.getStatistics().burnt == 1);
        press("R");
        CHECK(game.getStatistics().burnt == 0);
    }
    else if (scenario == "coop_summary")
    {
        press("BE1WWWWA1DDEEASSSDDDDEEDDE");
        CHECK(game.getStatistics().deliveries[0] == 1 && game.getStatistics().deliveries[1] == 0);
        press("MTE1ijiiij7llffjkkkllllffllf");
        CHECK(game.getStatistics().deliveries[1] == 1 && game.getStatistics().bestStreak == 0);
    }
    else if (scenario == "levels")
    {
        // 所有关卡必须可达，重开后恢复原始布局。
        for (char level : std::string("1234"))
        {
            press("ME");
            game.handleKey(level);
            if (game.getState() != GameState::playing) std::cerr << level << game.getFeedback();
            CHECK(game.getState() == GameState::playing);
            const auto& map = game.getLayout();
            const int heights[] = {8, 9, 9, 10};
            const int widths[] = {10, 11, 12, 12};
            CHECK(map.rows() == heights[level - '1']);
            CHECK(map.cols() == widths[level - '1']);
            CHECK(map.hasCounters());
            const auto info = game.levelSummary(level - '0');
            CHECK(info.rows == map.rows() && info.cols == map.cols() && !info.custom);
            const auto initial = map.serialize();
            press("R");
            CHECK(map.serialize() == initial);
        }
    }
    else if (scenario == "delivery")
    {
        // 绕过岛台，实际操作取料、切菜、装盘、出餐。
        press("E1");
        CHECK(game.getState() == GameState::playing);
        press("WWWWA1DDEE");
        press("S");
        CHECK(game.getKitchen().getPlayer().getRow() == 2);
        press("ASSSDDDDEEDDE");
        CHECK(game.getOrders().getScore() == 10);
        CHECK(game.getOrders().getCompletedCount() == 1);
        press("R");
        CHECK(game.getOrders().getScore() == 0);
        CHECK(game.getKitchen().getPlayer().getRow() == 6);
    }
    else if (scenario == "coop")
    {
        // 队友占据右侧格子时不能穿过，移开后可通行。
        press("BE1");
        CHECK(game.getState() == GameState::playing);
        CHECK(game.getKitchen().getPartner());
        press("D");
        CHECK(game.getKitchen().getPlayer().getCol() == 2);
        press("iD");
        CHECK(game.getKitchen().getPlayer().getCol() == 3);
    }
    else if (scenario == "editor")
    {
        // 跨尺寸切换后重置光标，不能编辑外围墙。
        press("L2SSSSSSSSDDDDDDDDDD");
        CHECK(game.getCursor() == game.getDraft().index(6, 8));
        press("ER");
        CHECK(game.getAnchor() == -1 && game.getCursor() == game.getDraft().index(1, 1));
        press("EDEV");
        CHECK(!game.serialize().empty());
        CHECK(game.getDraft().tile(1, 2) == 'I');
        press("2Y");
        CHECK(game.getState() == GameState::playing && game.getLayout().cols() == 10);
    }
    else if (scenario == "save_retry")
    {
        press("L2V");
        CHECK(game.hasPendingSave());
        const auto layout = game.serialize();
        game.finishSave(false);
        CHECK(!game.hasPendingSave() && game.getFeedback().find("无法写入") != std::string::npos);
        press("V");
        CHECK(game.hasPendingSave() && game.serialize() == layout);
        game.finishSave(true);
        CHECK(!game.hasPendingSave() && game.getFeedback().find("已保存") != std::string::npos);
        press("Y");
        CHECK(game.getState() == GameState::playing && game.hasPendingSave());
        game.finishSave(false);
        CHECK(game.getFeedback().find("无法写入") != std::string::npos);
    }
    else if (scenario == "storage")
    {
        // 旧存档迁移、无效输入不覆盖、扩图后可重新加载。
        CHECK(game.loadMap("#######" "#ICHPO#" "#.....#" "#..S..#" "#..X..#" "#######"));
        const auto saved = game.serialize();
        CHECK(!game.loadMap(saved + "#") && !game.loadMap("TK2:99999999999:7:"));
        CHECK(game.serialize() == saved);
        press("L2V");
        GameManager restored;
        CHECK(restored.loadMap(game.serialize()));
        CHECK(restored.serialize() == game.serialize());
        restored.handleKey('E');
        restored.handleKey('4');
        CHECK(restored.getLayout().rows() == 8);
    }
    else if (scenario == "invalid")
    {
        // 拒绝非矩形、重复出生点、断路和被其他工位遮挡的布局。
        CHECK(!MapValidator::check(KitchenMap({"###", "##"}), 1).empty());
        CHECK(!game.loadMap("#######" "#ICHPO#" "#.S...#" "#..S..#" "#..X..#" "#######"));
        CHECK(!game.loadMap("#######" "#ICHPO#" "#.....#" "#######" "#.SX..#" "#######"));
        CHECK(!game.loadMap("#######" "#ICHPO#" "#..X..#" "#.###.#" "#..S..#" "#######"));
    }
    else if (scenario == "shift_cycles")
    {
        press("E4");
        const auto original = game.getLayout().serialize();
        game.update(51);
        CHECK(game.getLayout().serialize() == original && game.getShiftTime() == 24);
        game.update(24);
        CHECK(game.getLayout().serialize() != original && game.getShiftTime() == 25);
        press("R");
        CHECK(game.getLayout().serialize() == original && game.getShiftTime() == 25);
        press("ME1");
        const auto fixed = game.getLayout().serialize();
        game.update(26);
        CHECK(game.getLayout().serialize() == fixed && game.getShiftTime() == 0);
    }
    else if (scenario == "shift")
    {
        // 暂停冻结换位计时，重开恢复保存时的工位位置。
        press("L2YP");
        game.update(25);
        CHECK(game.getLayout().tile(1, 1) == 'I');
        press("P");
        game.update(25);
        CHECK(game.getLayout().tile(1, 1) == 'C');
        CHECK(game.getLayout().tile(1, 3) == 'I');
        press("R");
        CHECK(game.getLayout().tile(1, 1) == 'I');
    }
    else if (scenario == "counter_slots")
    {
        // 两格独立存放，重复放置时台面和手中食材都必须保留。
        press("E1WWWWA1DDD ");
        const auto& kitchen = game.getKitchen();
        const auto* veg = kitchen.getCounterItem(3, 4);
        CHECK(veg && veg->getType() == IngredientType::vegetable);
        CHECK(kitchen.getPlayer().isEmpty());
        press("AAA2DDD ");
        CHECK(kitchen.getCounterItem(3, 4) == veg);
        const auto* meat = kitchen.getPlayer().getIngredient();
        CHECK(meat && meat->getType() == IngredientType::meat);
        press("DE");
        CHECK(kitchen.getCounterItem(3, 5) == meat);
        press("AE");
        CHECK(kitchen.getPlayer().getIngredient() == veg);
        CHECK(!kitchen.getCounterItem(3, 4));
        press("R");
        CHECK(!game.getKitchen().getCounterItem(3, 5));
        CHECK(game.getKitchen().getPlayer().isEmpty());
    }
    else if (scenario == "counter_handoff")
    {
        // 切菜台与备餐台共享站位，普通操作键切菜，专用键交接。
        press("BE1WWWWA1DDEE");
        const auto& kitchen = game.getKitchen();
        const auto* chopped = kitchen.getPlayer().getIngredient();
        CHECK(chopped && chopped->getState() == IngredientState::chopped);
        press(" D");
        CHECK(kitchen.getCounterItem(3, 3) == chopped);
        CHECK(kitchen.getPlayer().isEmpty());
        press("ijiiil");
        game.handleKey('\r');
        CHECK(kitchen.getPartner() && kitchen.getPartner()->getIngredient() == chopped);
        CHECK(!kitchen.getCounterItem(3, 3));
        game.handleKey('\r');
        CHECK(kitchen.getCounterItem(3, 3) == chopped);
        press("jA ");
        CHECK(kitchen.getPlayer().getIngredient() == chopped);
        CHECK(kitchen.getPartner()->isEmpty());
    }
    else if (scenario == "counter_cooking")
    {
        // 熟肉离炉后暂存不继续加热，暂停期间不能取回。
        press("E1WWWWA2DDDDDE");
        game.update(5.1f);
        press("E P ");
        const auto& kitchen = game.getKitchen();
        const auto* meat = kitchen.getCounterItem(3, 6);
        CHECK(meat && meat->getState() == IngredientState::cooked);
        press("P");
        game.update(10);
        press(" ");
        CHECK(kitchen.getPlayer().getIngredient() == meat);
        CHECK(meat->getState() == IngredientState::cooked);
    }
    else if (scenario == "counter_plate")
    {
        // 装盘台前禁止寄存餐盘，空手取空格也不能凭空生成食材。
        press("E1WDDDD ");
        const auto& kitchen = game.getKitchen();
        CHECK(kitchen.getPlayer().isEmpty());
        press("E ");
        CHECK(kitchen.getPlayer().getPlate());
        CHECK(!kitchen.getCounterItem(4, 6));
        press("E");
        CHECK(kitchen.getPlayer().isEmpty());
    }
    else if (scenario == "counter_reach")
    {
        // 八个台面都应有独立站位，中央完全被包围的台面不能通过校验。
        press("E1");
        const auto& map = game.getLayout();
        for (int col = 3; col <= 6; ++col)
        {
            CHECK(map.counterAt(2, col).row == 3);
            CHECK(map.counterAt(5, col).row == 4);
        }
        const KitchenMap blocked({"#########", "#ICHPO..#", "#.......#",
            "#..BBB..#", "#..BBB..#", "#..BBB..#", "#WS.....#", "#########"});
        CHECK(!MapValidator::check(blocked, 1).empty());
    }
    else if (scenario == "wash_cycle")
    {
        // 第一份沙拉正常交付，第二份丢弃。用完两只盘后必须洗碗。
        press("E1WWWWA1DDEEASSSDDDDEEDDE");
        const auto& plates = game.getKitchen().getPlates();
        CHECK(plates.getCleanCount() == 1 && plates.getDirtyCount() == 1);
        CHECK(game.getOrders().getScore() == 10);
        press("AAAAAAWWWA1DDEEASSSDDDDEEQ");
        CHECK(plates.getDirtyCount() == 2 && !plates.canPlate());
        press("E");
        CHECK(game.getKitchen().getPlayer().isEmpty());
        press("AAAASE");
        CHECK(plates.getWasher().getRemaining() == 3.0f);
        CHECK(plates.getDirtyCount() == 1);
        game.update(1.0f);
        press("EEP");
        game.update(10.0f);
        CHECK(plates.getWasher().getRemaining() == 2.0f);
        press("PW");
        game.update(2.0f);
        CHECK(!plates.getWasher().isBusy() && plates.getCleanCount() == 1);
        press("DDDDE");
        CHECK(game.getKitchen().getPlayer().getPlate());
        CHECK(plates.getCleanCount() == 0 && plates.getDirtyCount() == 1);
        press("EAAAASE");
        CHECK(plates.getWasher().isBusy());
        press("R");
        const auto& reset = game.getKitchen().getPlates();
        CHECK(reset.getCleanCount() == 2 && !reset.getWasher().isBusy());
        CHECK(reset.getDirtyCount() == 0);
    }
    else if (scenario == "wash_discard")
    {
        // 缺盘时保留手上食材。空盘可直接归还，丢弃食物才产生脏盘。
        press("E1EWDDDDEQ");
        const auto& kitchen = game.getKitchen();
        const auto& plates = kitchen.getPlates();
        CHECK(kitchen.getPlayer().getPlate() && plates.getDirtyCount() == 0);
        press("E");
        CHECK(plates.getCleanCount() == 2);
        for (int i = 0; i < 2; ++i)
        {
            press("AAAAWWWA1DDEEASSSDDDDEEQ");
            CHECK(plates.getDirtyCount() == i + 1);
        }
        press("AAAAWWWA1DDEEASSSDDDDE");
        CHECK(kitchen.getPlayer().getIngredient());
        CHECK(!plates.getTablePlate() && !plates.canPlate());
    }
    else if (scenario == "wash_coop")
    {
        // 两人分别端盘，空盘归还不能覆盖队友的餐盘。
        press("BE1WDDDDE");
        const auto& kitchen = game.getKitchen();
        const auto& plates = kitchen.getPlates();
        const auto* first = kitchen.getPlayer().getPlate();
        CHECK(first && plates.getCleanCount() == 1);
        press("Allilf");
        CHECK(kitchen.getPartner()->getPlate() && kitchen.getPartner()->getPlate() != first);
        CHECK(plates.getCleanCount() == 0);
        press("flDE");
        CHECK(plates.getCleanCount() == 2 && plates.getDirtyCount() == 0);
        CHECK(!kitchen.getPartner()->getPlate() && kitchen.getPlayer().isEmpty());
    }
    else if (scenario == "wash_wrong")
    {
        // 错单自动回收并清空餐盘，队友无需手动丢弃即可洗碗。
        press("BE1WWWWA1DDEEASSSDDDDE");
        const auto& kitchen = game.getKitchen();
        const auto& plates = kitchen.getPlates();
        CHECK(plates.getTablePlate() && plates.getCleanCount() == 1);
        press("AAAAWWWA1DDEEASSSDDDDEE");
        const auto* held = kitchen.getPlayer().getPlate();
        CHECK(held && held->getIngredientCount() == 2);
        press("DDE");
        CHECK(game.getFeedback().find("多了切好的蔬菜") != std::string::npos);
        CHECK(game.getOrders().getWrongCount() == 1);
        CHECK(kitchen.getPlayer().isEmpty() && held->getIngredientCount() == 0);
        CHECK(plates.getCleanCount() == 1 && plates.getDirtyCount() == 1);
        CHECK(game.getOrders().getCompletedCount() == 0);
        CHECK(game.getOrders().getOrders().size() == 3);
        CHECK(game.getOrders().getScore() == 0);
        press("E");
        CHECK(plates.getDirtyCount() == 1);
        press("jf");
        CHECK(plates.getWasher().isBusy() && plates.getDirtyCount() == 0);
        game.update(8.0f);
        CHECK(plates.getCleanCount() == 2 && !plates.getWasher().isBusy());
    }
    else if (scenario == "wash_config")
    {
        // 四关分别验证初始盘数、清洗时间及大步长更新只返还一只盘。
        const int counts[] = {2, 2, 3, 2};
        const float durations[] = {3, 4, 4, 5};
        for (int i = 0; i < 4; ++i)
        {
            press("ME");
            game.handleKey(static_cast<char>('1' + i));
            CHECK(game.getState() == GameState::playing);
            CHECK(game.getKitchen().getPlates().getCleanCount() == counts[i]);
            CHECK(game.getKitchen().getPlates().getWasher().getDuration() == durations[i]);
            PlateManager pool(counts[i], durations[i]);
            Player player(0, 0);
            CHECK(pool.startWashing() == WashResult::noDirtyPlate);
            CHECK(pool.serve(player));
            std::unique_ptr<Plate> dish;
            CHECK(player.putPlate(dish));
            pool.returnDirty(std::move(dish));
            CHECK(pool.startWashing() == WashResult::started);
            CHECK(pool.getWasher().getRemaining() == durations[i]);
            CHECK(pool.startWashing() == WashResult::busy);
            CHECK(!pool.update(-1) && pool.update(10) && !pool.update(10));
            CHECK(pool.getCleanCount() == counts[i]);
        }
    }
    else if (scenario == "wash_legacy")
    {
        // 旧版带尺寸存档迁移后可以进入第四关，损坏的新存档不能覆盖它。
        const std::string old = "#######" "#ICHPO#" "#.....#" "#..S..#" "#..X..#" "#######";
        CHECK(game.loadMap("TK2:6:7:" + old));
        CHECK(game.serialize().find('W') != std::string::npos);
        CHECK(!game.loadMap("TK3:6:7:" + old));
        press("E4");
        CHECK(game.getState() == GameState::playing);
        CHECK(game.getLayout().tile(4, 1) == 'W');
    }
    else if (scenario == "wash_timeout")
    {
        // 订单过期只拒绝交付，保留同一只餐盘与菜品。
        press("E1WWWWA1DDEEASSSDDDDEEDD");
        const auto& kitchen = game.getKitchen();
        const auto* held = kitchen.getPlayer().getPlate();
        CHECK(held && held->getIngredientCount() == 1);
        game.update(91);
        press("E");
        CHECK(game.getOrders().getExpiredCount() == 1);
        CHECK(game.getOrders().getScore() == 0);
        CHECK(kitchen.getPlayer().getPlate() == held && held->getIngredientCount() == 1);
        CHECK(kitchen.getPlates().getDirtyCount() == 0);
        press("AAE");
        CHECK(kitchen.getPlates().getTablePlate() == held);
    }
    else if (scenario == "dish_hint")
    {
        // 实际制作一份缺菜的拼盘，验证装盘、端盘和错单回收前的提示。
        press("E1WWWWA3DDEEDDDE");
        game.update(5.1f);
        press("EDSSSAE");
        CHECK(game.getFeedback().find("缺少切好的蔬菜") != std::string::npos);
        press("E");
        CHECK(game.getFeedback().find("缺少切好的蔬菜") != std::string::npos);
        CHECK(game.getKitchen().getPlates().getDirtyCount() == 0);
        press("DDE");
        CHECK(game.getFeedback().find("缺少切好的蔬菜") != std::string::npos);
        CHECK(game.getKitchen().getPlates().getDirtyCount() == 1);
        CHECK(game.getOrders().getScore() == 0 && game.getOrders().getOrders().size() == 3);
    }
    else if (scenario == "prep_hint")
    {
        // 未加工食材被拒绝后仍在手中，净盘库存不变。
        press("E1WWWWA3DDDDDDSSSAE");
        CHECK(game.getFeedback().find("先切配") != std::string::npos);
        CHECK(game.getKitchen().getPlayer().getIngredient());
        CHECK(game.getKitchen().getPlates().getCleanCount() == 2);
    }
    else if (scenario == "special_levels")
    {
        // 第一关沿用原规则，第三关的第二张双烤餐从到单时刻开始计时。
        press("E1");
        for (const auto& order : game.getOrders().getOrders())
        {
            CHECK(order.getKind() == OrderKind::normal);
        }
        press("ME3");
        game.update(32);
        const auto& active = game.getOrders().getOrders();
        CHECK(active.size() == 3 && active.back().getKind() == OrderKind::vip);
        CHECK(active.back().getRemainingTime() == 108 && active.back().getReward() == 55);
        CHECK(active.front().getReward() == 40);
        game.update(27);
        // 第55秒又到了一张沙拉单，原来的双烤餐仍在第三位。
        CHECK(active.size() == 4 && active.back().getKind() == OrderKind::normal);
        CHECK(active[2].getKind() == OrderKind::vip && active[2].getReward() == 50);
    }
    else if (scenario == "special_delivery")
    {
        // 第二关实际取菜、切配、装盘、出餐，验证得分与餐盘回收。
        press("E2WA1SSSSEEDDDDDDDDEEWWWWE");
        CHECK(game.getOrders().getScore() == 20);
        CHECK(game.getOrders().getSpecialTotal() == 10);
        CHECK(game.getFeedback().find("特殊单 +10") != std::string::npos);
        CHECK(game.getKitchen().getPlates().getDirtyCount() == 1);
        press("R");
        game.update(45);
        press("WA1SSSSEEDDDDDDDDEEWWWWE");
        CHECK(game.getOrders().getScore() == 10 && game.getOrders().getSpecialTotal() == 0);
    }
    else if (scenario == "special_time")
    {
        // 关闭连击不关闭特殊单，暂停和重开分别冻结、恢复奖励。
        press("TE4");
        const auto& active = game.getOrders().getOrders();
        CHECK(!game.hasCombo() && active.size() == 2);
        CHECK(active[0].getReward() == 45 && active[1].getReward() == 20);
        press("P");
        game.update(50);
        CHECK(active[0].getReward() == 45 && active[1].getReward() == 20);
        press("P");
        game.update(40);
        CHECK(active[0].getReward() == 40 && active[1].getReward() == 10);
        press("R");
        CHECK(active.size() == 2 && active[0].getReward() == 45);
    }
    else if (scenario == "zone_exchange")
    {
        // 玩家二绕到横台下方，直接接过玩家一放在上方的蔬菜。
        press("BE2ijjkkkll");
        press("WA1SDD ");
        const auto& kitchen = game.getKitchen();
        const auto* food = kitchen.getCounterItem(4, 3);
        CHECK(food && food->getType() == IngredientType::vegetable);
        CHECK(kitchen.getPartner()->getRow() == 5);
        game.handleKey('\r');
        CHECK(kitchen.getPartner()->getIngredient() == food);
        CHECK(!kitchen.getCounterItem(4, 3));
        press("jjkf");
        CHECK(!kitchen.getBoard().isEmpty());
    }
    else if (scenario == "twin_cooking")
    {
        // 左炉加热切好的土豆，右炉加热肉，再沿下方通道合并装盘。
        press("E3AWWWWD3AAASSEEWWE");
        press("DDD2DDDDE");
        const auto& kitchen = game.getKitchen();
        CHECK(kitchen.getStove().getIsHeating() && kitchen.getSecondStove().getIsHeating());
        game.update(5.1f);
        press("ESSE");
        CHECK(kitchen.getPlates().getTablePlate());
        press("WWAAAAAAAE");
        press("DDSSSSDDDDDWWEE");
        CHECK(kitchen.getPlayer().getPlate() && kitchen.getPlayer().getPlate()->getIngredientCount() == 2);
        press("SSDE");
        CHECK(game.getOrders().getScore() == 40);
        CHECK(kitchen.getPlates().getDirtyCount() == 1);
    }
    else if (scenario == "moving_mash")
    {
        // 第四关从左上取料、右上切配，经中央炉灶和左下压泥台完成贵宾单。
        press("E4AAWWW3DDDDDDDDDEEAAAAASE");
        CHECK(game.getKitchen().getStove().getIsHeating());
        game.update(5.1f);
        press("EDSSAAAAASE");
        const auto* mash = game.getKitchen().getPlayer().getIngredient();
        CHECK(mash && mash->getState() == IngredientState::mashed);
        press("DSDDDDEEDDDDE");
        CHECK(game.getOrders().getScore() == 45);
        CHECK(game.getOrders().getSpecialTotal() == 15);
    }
    else if (scenario == "moving_exchange")
    {
        // 换位只改变取料和切配，不改变备餐格的内容。
        press("E4AAWWW1DD ");
        const auto* food = game.getKitchen().getCounterItem(3, 3);
        CHECK(food);
        game.update(25);
        CHECK(game.getLayout().tile(1, 1) == 'C' && game.getLayout().tile(1, 10) == 'I');
        CHECK(MapValidator::check(game.getLayout(), 4).empty());
        press(" ");
        CHECK(game.getKitchen().getPlayer().getIngredient() == food);
        game.update(25);
        CHECK(game.getLayout().tile(1, 1) == 'I');
    }
    else if (scenario == "expanded_editor")
    {
        // 三个模板均可保存；更换草稿并退出不覆盖之前的存档。
        press("L1V");
        CHECK(game.levelSummary(4).custom && game.levelSummary(4).cols == 7);
        const auto old = game.serialize();
        press("RM");
        CHECK(game.serialize() == old);
        // 试玩默认第四关及重开都不覆盖小图存档。
        press("E5R");
        CHECK(game.getState() == GameState::playing && game.getLevel() == 4);
        CHECK(game.getLayout().cols() == 12 && game.serialize() == old);
        press("ME4");
        CHECK(game.getLayout().cols() == 7);
        press("MLRV");
        CHECK(game.getDraft().rows() == 10 && game.getDraft().cols() == 12);
        GameManager restored;
        CHECK(restored.loadMap(game.serialize()));
        CHECK(restored.levelSummary(4).cols == 12);
        restored.handleKey('E');
        restored.handleKey('4');
        CHECK(restored.getLayout().hasCounters());
        CHECK(restored.getLayout().tile(6, 8) == 'B');
    }
    else if (scenario == "expanded_coop")
    {
        // 双人出生位置必须分开，纵向备餐台两侧均可操作。
        press("B");
        for (char level : std::string("234"))
        {
            press("ME");
            game.handleKey(level);
            CHECK(game.getState() == GameState::playing);
            const auto& kitchen = game.getKitchen();
            const auto* other = kitchen.getPartner();
            CHECK(other && game.getLayout().isWalkable(other->getRow(), other->getCol()));
            CHECK(other->getCol() != kitchen.getPlayer().getCol() ||
                  other->getRow() != kitchen.getPlayer().getRow());
        }
        press("ME3");
        for (int row = 3; row <= 5; ++row)
        {
            CHECK(game.getLayout().counterAt(row, 4).col == 5);
            CHECK(game.getLayout().counterAt(row, 6).col == 5);
        }
    }
    else return 2;
    return 0;
}
