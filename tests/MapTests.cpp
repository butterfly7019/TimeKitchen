#include <iostream>
#include <string>

#include "GameManager.h"
#include "MapValidator.h"

#define CHECK(condition) do { if (!(condition)) { \
    std::cerr << __LINE__ << ": " #condition; return 1; } } while (false)

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    const std::string scenario = argv[1];
    GameManager game;
    const auto press = [&game](const std::string& keys) {
        for (char key : keys) game.handleKey(key);
    };

    if (scenario == "levels")
    {
        // 所有关卡必须可达，重开后恢复原始布局。
        for (char level : std::string("1234"))
        {
            press("ME");
            game.handleKey(level);
            CHECK(game.getState() == GameState::playing);
            const auto& map = game.getLayout();
            CHECK(map.rows() == (level == '1' ? 8 : 6));
            CHECK(map.cols() == (level == '1' ? 10 : 7));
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
        CHECK(game.getAnchor() == -1 && game.getCursor() == 8);
        press("EDEV");
        CHECK(!game.serialize().empty());
        CHECK(game.getDraft().tile(1, 2) == 'I');
        press("2Y");
        CHECK(game.getState() == GameState::playing && game.getLayout().cols() == 10);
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
            "#..BBB..#", "#..BBB..#", "#..BBB..#", "#.S.....#", "#########"});
        CHECK(!MapValidator::check(blocked, 1).empty());
    }
    else return 2;
    return 0;
}
