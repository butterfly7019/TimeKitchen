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
    else return 2;
    return 0;
}
