#include "PlayerInteraction.h"
#include "DishFeedback.h"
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
    const KitchenMap& layout, bool second) const
{
    const Player& player = second && partner ? *partner : first;
    return layout.stationAt(player.getRow(), player.getCol());
}

const Ingredient* PlayerInteraction::getCounterItem(int row, int col) const
{
    const auto it = counters.find({row, col});
    return it == counters.end() ? nullptr : it->second.getIngredient();
}

std::string PlayerInteraction::useCounter(Player& player, const StationTarget& target)
{
    if (target.tile != 'B')
    {
        return "请先靠近中央备餐台";
    }
    if (player.getPlate())
    {
        return "备餐台只存食材，请先放回餐盘";
    }

    auto& counter = counters[{target.row, target.col}];
    if (player.isEmpty())
    {
        return player.takeIngredient(counter) ? "已取回食材" : "这格备餐台是空的";
    }
    return player.putIngredient(counter) ? "已放到备餐台，队友也可以取走" : "这格已有食材，请换一个空位";
}

std::string PlayerInteraction::act(char key, const KitchenMap& layout,
                                   OrderManager& orders, bool second)
{
    if (second && !partner) return "";
    Player& player = second ? *partner : first;
    const Player* other = second ? &first : partner.get();
    if (key == 'Q')
    {
        if (player.getPlate())
        {
            if (!player.getPlate()->getIngredientCount()) return "空盘请放回装盘台";
            std::unique_ptr<Plate> discarded;
            player.putPlate(discarded);
            plates.returnDirty(std::move(discarded));
            return "盘中食物已丢弃，脏盘已送至洗碗台";
        }
        return player.discard() ? "已丢弃食材" : "手中没有物品";
    }
    int dr = (key == 'S') - (key == 'W');
    int dc = (key == 'D') - (key == 'A');
    if ((dr || dc) && other && other->getRow() == player.getRow()+dr &&
        other->getCol() == player.getCol()+dc) return "队友在前方";
    if (dr || dc)
        return player.move(dr, dc, layout) ? "" : "前方不可通行";
    if (key == ' ')
    {
        return useCounter(player, layout.counterAt(player.getRow(), player.getCol()));
    }
    const auto target = findAdjacentStation(layout, second);
    const char cell = target.tile;
    if (key == 'E' && cell == 'B')
    {
        return useCounter(player, target);
    }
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
    if (cell == 'W')
    {
        switch (plates.startWashing())
        {
        case WashResult::started: return "开始洗碗，可以离开处理其他工作";
        case WashResult::busy: return "洗碗台正在工作";
        case WashResult::noDirtyPlate: return "暂无脏盘";
        }
    }
    if (cell == 'P')
    {
        if (player.getPlate()) return plates.putBack(player) ? "已放回餐盘" : "装盘台已有菜品";
        if (!plates.canPlate())
        {
            if (plates.getDirtyCount()) return "没有净盘，请到洗碗台按 E";
            if (plates.getWasher().isBusy()) return "没有净盘，请等待清洗完成";
            return "餐盘都在使用中，请先归还或交付";
        }
        if (player.isEmpty())
        {
            if (!plates.serve(player)) return "没有餐盘";
            return "已端盘，" + DishFeedback::describe(orders.inspect(*player.getPlate()));
        }
        if (!player.putIngredient(table)) return "装盘台不可用";
        if (!table.process(rules))
        {
            player.takeIngredient(table);
            return DishFeedback::cannotPlate(*player.getIngredient());
        }
        auto item = table.takeIngredient();
        plates.addFood(item);
        return DishFeedback::describe(orders.inspect(*plates.getTablePlate())) +
            "，空手按 E 端盘";
    }
    if (cell != 'O') return "这里没有工位";
    std::unique_ptr<Plate> tray;
    if (!player.putPlate(tray)) return "请端盘出餐";
    const auto result = output.deliver(*tray, orders);
    if (result == DeliveryResult::success || result == DeliveryResult::wrongDish)
    {
        // 回收会清空餐盘，必须先取得错单原因。
        const std::string feedback = result == DeliveryResult::success ? "出餐成功" :
            "错单，不得分。" + DishFeedback::describe(orders.inspect(*tray));
        plates.returnDirty(std::move(tray));
        return feedback + "，脏盘已送至洗碗台";
    }
    player.takePlate(tray);
    if (result == DeliveryResult::expired)
    {
        return "订单已超时，餐盘已保留";
    }
    if (result == DeliveryResult::emptyPlate) return "空盘不能交付";
    if (result == DeliveryResult::noOrder) return "没有有效订单";
    if (result == DeliveryResult::burnt) return "烧焦菜品不得分";
    return "交付失败，餐盘已保留";
}
