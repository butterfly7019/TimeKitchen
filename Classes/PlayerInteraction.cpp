#include "PlayerInteraction.h"
#include <utility>

std::string PlayerInteraction::processAt(Player& player, WorkStation& station, bool heating)
{
    if (player.isEmpty())
    {
        if (!player.takeIngredient(station)) return "工位为空";
        if (player.getIngredient()->getState() == IngredientState::burnt)
            return "食材已烧焦，按 Q 丢弃";
        return "已取回食材";
    }
    if (!station.isEmpty()) return "工位被占用，请空手取回";
    if (!player.putIngredient(station)) return "请先放回餐盘";
    if (station.process(rules)) return heating ? "5 秒成熟，再过 3 秒烧焦" : "切好，按 E 取回";
    // 加工条件不满足，回滚本次放置。
    player.takeIngredient(station);
    return heating ? "只能加热生肉或切好的土豆" : "只能切生蔬菜或生土豆";
}

StationTarget PlayerInteraction::findAdjacentStation(
    const std::vector<std::string>& layout, bool second) const
{
    const Player& player = second && partner ? *partner : first;
    // 相邻工位不止一个时，按上、右、下、左的顺序选取。
    constexpr int offsets[][2] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
    for (const auto& offset : offsets)
    {
        const int row = player.getRow() + offset[0];
        const int col = player.getCol() + offset[1];
        if (row < 0 || row >= static_cast<int>(layout.size()) ||
            col < 0 || col >= static_cast<int>(layout[row].size()))
        {
            continue;
        }

        const char tile = layout[row][col];
        if (tile == 'X' || tile == 'I' || tile == 'C' || tile == 'H' || tile == 'J' ||
            tile == 'P' || tile == 'O')
        {
            return {row, col, tile};
        }
    }

    return {-1, -1, '\0'};
}

std::string PlayerInteraction::act(char key, const std::vector<std::string>& layout,
                                   OrderManager& orders, bool second)
{
    if (second && !partner) return "";
    Player& player = second ? *partner : first;
    const Player* other = second ? &first : partner.get();
    if (key == 'Q')
    {
        if (player.getPlate() && !player.getPlate()->getIngredientCount()) return "餐盘已空";
        return player.discard() ? "已丢弃，空盘可在装盘台放回" : "手中没有物品";
    }
    int dr = (key == 'S') - (key == 'W');
    int dc = (key == 'D') - (key == 'A');
    if ((dr || dc) && other && other->getRow() == player.getRow()+dr &&
        other->getCol() == player.getCol()+dc) return "队友在前方";
    if (dr || dc)
        return player.move(dr, dc, layout) ? "" : "前方不可通行";
    const char cell = findAdjacentStation(layout,second).tile;
    if (cell == '\0')
    {
        return "请先靠近工位";
    }
    if (key >= '1' && key <= '3')
    {
        if (cell != 'I') return "请先到取料台";
        auto type = key == '1' ? IngredientType::vegetable :
                    key == '2' ? IngredientType::meat : IngredientType::potato;
        return player.takeIngredient(IngredientSource(type)) ? "取料成功" : "手中已有物品";
    }
    if (key != 'E') return "按 E 操作";
    if (cell == 'I') return second ? "7 蔬菜   8 肉   9 土豆" : "1 蔬菜   2 肉   3 土豆";
    if (cell == 'X') return player.mashPotato() ? "已压成土豆泥，可装盘" : "请拿熟土豆来压泥";
    if (cell == 'J') return processAt(player, secondStove, true);
    if (cell == 'C' || cell == 'H')
        return cell == 'C' ? processAt(player, board, false) : processAt(player, stove, true);
    if (cell == 'P')
    {
        if (player.getPlate()) return player.putPlate(plate) ? "已放回餐盘" : "台面已满";
        if (!plate) return "餐盘在队友手中";
        if (player.isEmpty()) return player.takePlate(plate) ? "已端盘" : "没有餐盘";
        if (!plate || !player.putIngredient(table)) return "装盘台不可用";
        if (!table.process(rules))
        {
            player.takeIngredient(table);
            return "未加工完成或已烧焦，无法装盘";
        }
        auto item = table.takeIngredient();
        plate->addIngredient(item);
        return "已装盘，空手按 E 端盘";
    }
    if (cell != 'O') return "这里没有工位";
    std::unique_ptr<Plate> tray;
    if (!player.putPlate(tray)) return "请端盘出餐";
    auto result = output.deliver(*tray, orders);
    if (result == DeliveryResult::success)
    {
        plate = std::move(tray);
        return "出餐成功，空盘已归位";
    }
    orders.breakCombo();
    player.takePlate(tray);
    if (result == DeliveryResult::expired)
    {
        return "订单已超时，餐盘已保留";
    }
    if (result == DeliveryResult::emptyPlate) return "空盘不能交付";
    if (result == DeliveryResult::noOrder) return "没有有效订单";
    if (result == DeliveryResult::burnt) return "烧焦菜品不得分";
    return "错单，餐盘已保留";
}
