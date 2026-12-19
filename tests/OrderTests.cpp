#include <iostream>
#include <memory>
#include <string>

#include "DeliveryStation.h"
#include "DishFeedback.h"

#define CHECK(condition) if (!(condition)) { std::cerr << __LINE__ << ": " #condition; return 1; }

using Type = IngredientType;
using State = IngredientState;
const IngredientRequirement veg{Type::vegetable, State::chopped};
const IngredientRequirement potato{Type::potato, State::cooked};
const Recipe salad("salad", {veg});

void add(Plate& plate, IngredientRequirement item = veg)
{
    auto ingredient = std::make_unique<Ingredient>(item.type);
    ingredient->setState(item.state);
    plate.addIngredient(ingredient);
}

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    const std::string scenario = argv[1];
    OrderManager orders;
    Plate plate;
    const DeliveryStation station;
    const auto deliver = [&]() { return station.deliver(plate, orders); };
    if (scenario == "invalid")
    {
        // 交付台拒绝无效菜品且不加分，餐盘回收由玩家交互层处理。
        CHECK(deliver() == DeliveryResult::emptyPlate);
        add(plate);
        CHECK(deliver() == DeliveryResult::noOrder);
        orders.addOrder(Order(salad, 10, 10));
        add(plate);
        CHECK(deliver() == DeliveryResult::wrongDish);
        CHECK(plate.getIngredientCount() == 2);
        plate.clear();
        add(plate, {Type::meat, State::burnt});
        CHECK(deliver() == DeliveryResult::burnt);
        CHECK(plate.getIngredientCount() == 1 && orders.getScore() == 0);
        CHECK(orders.getOrders().size() == 1);
    }
    else if (scenario == "priority")
    {
        // 同菜品优先匹配最先加入的有效订单，一次交付只能结算一单。
        orders.addOrder(Order(salad, 1, 3));
        orders.addOrder(Order(salad, 20, 10));
        orders.addOrder(Order(salad, 5, 25));
        orders.update(1);
        add(plate);
        CHECK(deliver() == DeliveryResult::success);
        CHECK(orders.getScore() == 10 && orders.getCompletedCount() == 1);
        CHECK(orders.getOrders().size() == 1 && orders.getOrders()[0].getReward() == 25);
        CHECK(deliver() == DeliveryResult::emptyPlate && orders.getScore() == 10);
    }
    else if (scenario == "timeout")
    {
        // 同时到期的订单均应移除，重开后清除超时记录。
        CHECK(!orders.addOrder(Order(salad, 0, 10)));
        orders.addOrder(Order(salad, 2, 10));
        orders.addOrder(Order(salad, 2, 20));
        orders.update(-1);
        orders.update(2);
        add(plate);
        CHECK(deliver() == DeliveryResult::expired);
        CHECK(orders.getExpiredCount() == 2 && orders.getScore() == 0);
        CHECK(plate.getIngredientCount() == 1);
        orders.reset();
        CHECK(deliver() == DeliveryResult::noOrder && orders.getExpiredCount() == 0);
    }
    else if (scenario == "recipe")
    {
        // 拼盘必须满足食材种类、数量和加工状态的要求，装盘顺序不限。
        const Recipe platter("platter", {potato, veg});
        add(plate);
        CHECK(!platter.matches(plate));
        add(plate, {Type::potato, State::raw});
        CHECK(!platter.matches(plate));
        plate.clear();
        add(plate);
        add(plate, potato);
        CHECK(platter.matches(plate));
        CHECK(!Recipe("double", {veg, veg}).matches(plate));
    }
    else if (scenario == "combo")
    {
        // 验证连击奖励逐次递增并封顶，计时归零时连击失效。
        for (int expected : {0, 5, 10, 15, 15})
        {
            orders.addOrder(Order(salad, 60, 10));
            add(plate);
            CHECK(deliver() == DeliveryResult::success);
            CHECK(orders.getLastBonus() == expected);
        }
        CHECK(orders.getScore() == 95 && orders.getBonus() == 45);
        orders.update(19);
        CHECK(orders.getStreak() == 5);
        orders.update(1);
        CHECK(orders.getStreak() == 0 && orders.getLastBonus() == 0);
    }
    else if (scenario == "interruption")
    {
        // 错单和订单超时都会中断连击，错单后下一次成功交付只得基础分。
        orders.addOrder(Order(salad, 30, 10));
        orders.addOrder(Order(salad, 30, 10));
        add(plate);
        CHECK(deliver() == DeliveryResult::success && orders.getStreak() == 1);
        add(plate, potato);
        CHECK(deliver() == DeliveryResult::wrongDish && orders.getStreak() == 0);
        plate.clear();
        add(plate);
        CHECK(deliver() == DeliveryResult::success && orders.getScore() == 20);
        orders.addOrder(Order(salad, 1, 10));
        orders.update(1);
        CHECK(orders.getStreak() == 0 && orders.getComboTime() == 0);
    }
    else if (scenario == "reset")
    {
        // 关闭连击后只计基础分，重开时清零分数并保留模式设置。
        orders.setCombo(false);
        for (int i = 0; i < 2; ++i)
        {
            orders.addOrder(Order(salad, 10, 10));
            add(plate);
            CHECK(deliver() == DeliveryResult::success);
        }
        CHECK(orders.getScore() == 20 && orders.getStreak() == 0);
        orders.reset();
        CHECK(orders.getScore() == 0 && orders.getCompletedCount() == 0);
        orders.addOrder(Order(salad, 10, 10));
        add(plate);
        CHECK(deliver() == DeliveryResult::success && orders.getStreak() == 0);
    }
    else if (scenario == "missing")
    {
        // 熟土豆只能对应拼盘，提示缺少切好的蔬菜。
        orders.addOrder(Order(salad, 20, 10));
        orders.addOrder(Order(Recipe("拼盘", {veg, potato}), 20, 30));
        add(plate, potato);
        const auto report = orders.inspect(plate);
        CHECK(report.status == DishStatus::incomplete);
        CHECK(report.recipeName == "拼盘" && report.difference.missing.size() == 1);
        CHECK(DishFeedback::describe(report).find("缺少切好的蔬菜") != std::string::npos);
    }
    else if (scenario == "quantity")
    {
        // 同一份食材不能重复匹配，多出的同类食材合并数量。
        orders.addOrder(Order(salad, 20, 10));
        add(plate);
        add(plate);
        add(plate);
        const auto report = orders.inspect(plate);
        CHECK(report.difference.extra.size() == 2);
        CHECK(DishFeedback::describe(report).find("×2") != std::string::npos);
        const Recipe four("四份", {veg, veg, veg, veg});
        CHECK(four.compare(plate).missing.size() == 1);
    }
    else if (scenario == "state")
    {
        // 要求同种食材的两种状态时，先配对完全一致的那一份。
        const IngredientRequirement mash{Type::potato, State::mashed};
        const Recipe mixed("土豆双拼", {mash, potato});
        orders.addOrder(Order(mixed, 20, 20));
        add(plate, potato);
        add(plate, {Type::potato, State::chopped});
        const auto diff = orders.inspect(plate).difference;
        CHECK(diff.wrongState.size() == 1 && diff.changes() == 1);
        CHECK(diff.wrongState.front().expected.state == State::mashed);
        CHECK(diff.wrongState.front().actual == State::chopped);
        plate.clear();
        add(plate, potato);
        add(plate, mash);
        CHECK(mixed.matches(plate));
    }
    else if (scenario == "ambiguity")
    {
        // 重复订单不造成歧义，不同配方同样接近时不猜玩家意图。
        const Recipe combo("拼盘", {veg, potato});
        orders.addOrder(Order(combo, 20, 30));
        orders.addOrder(Order(combo, 30, 30));
        add(plate, potato);
        CHECK(orders.inspect(plate).status == DishStatus::incomplete);
        orders.addOrder(Order(Recipe("双烤", {potato, {Type::meat, State::cooked}}), 30, 40));
        CHECK(orders.inspect(plate).status == DishStatus::ambiguous);
    }
    else if (scenario == "preview")
    {
        // 预检不会结算、消耗餐盘或中断连击。
        orders.addOrder(Order(salad, 20, 10));
        orders.addOrder(Order(salad, 20, 10));
        add(plate);
        CHECK(deliver() == DeliveryResult::success);
        add(plate);
        CHECK(orders.inspect(plate).status == DishStatus::ready);
        add(plate);
        CHECK(orders.inspect(plate).status == DishStatus::incomplete);
        CHECK(orders.getOrders().size() == 1 && orders.getScore() == 10);
        CHECK(plate.getIngredientCount() == 2 && orders.getStreak() == 1);
    }
    else if (scenario == "priority_preview")
    {
        // 有效完整匹配优先，其次是已超时的完整配方，最后才是近似菜谱。
        orders.addOrder(Order(Recipe("拼盘", {veg, potato}), 30, 30));
        orders.addOrder(Order(salad, 1, 10));
        add(plate);
        CHECK(orders.inspect(plate).status == DishStatus::ready);
        orders.update(1);
        CHECK(orders.inspect(plate).status == DishStatus::expired);
        orders.addOrder(Order(salad, 10, 10));
        CHECK(orders.inspect(plate).recipeName == salad.getName());
        CHECK(deliver() == DeliveryResult::success);
    }
    else if (scenario == "unrelated")
    {
        CHECK(orders.inspect(plate).status == DishStatus::empty);
        add(plate, potato);
        CHECK(orders.inspect(plate).status == DishStatus::noOrder);
        orders.addOrder(Order(salad, 20, 10));
        CHECK(orders.inspect(plate).status == DishStatus::unrelated);
        add(plate, {Type::meat, State::burnt});
        CHECK(orders.inspect(plate).status == DishStatus::burnt);
    }
    else if (scenario == "rush")
    {
        // 恰好剩一半时奖励消失，但仍可按基础分交付。
        Order rush(salad, 90, 10, OrderKind::rush);
        rush.update(44.5f);
        CHECK(rush.getReward() == 20);
        rush.update(0.5f);
        CHECK(rush.getReward() == 10);
        CHECK(orders.addOrder(rush));
        add(plate);
        CHECK(deliver() == DeliveryResult::success);
        CHECK(orders.getScore() == 10 && orders.getSpecialTotal() == 0);
    }
    else if (scenario == "vip")
    {
        // 各档边界采用剩余时间严格大于阈值的规则。
        Order vip(salad, 100, 30, OrderKind::vip);
        for (int bonus : {15, 10, 5, 0})
        {
            CHECK(vip.getSpecialBonus() == bonus);
            CHECK(vip.getReward() == 30 + bonus);
            vip.update(25);
        }
        CHECK(vip.isExpired() && vip.getReward() == 0);
        CHECK(!orders.addOrder(vip));
    }
    else if (scenario == "special_fifo")
    {
        // 同菜按下单顺序结算，不能跳过先到的普通单领取高额奖励。
        orders.setCombo(false);
        orders.addOrder(Order(salad, 90, 10));
        orders.addOrder(Order(salad, 100, 10, OrderKind::vip));
        add(plate);
        CHECK(deliver() == DeliveryResult::success);
        CHECK(orders.getScore() == 10 && orders.getSpecialTotal() == 0);
        CHECK(orders.getOrders().front().getKind() == OrderKind::vip);
        orders.update(25);
        add(plate);
        CHECK(deliver() == DeliveryResult::success);
        CHECK(orders.getScore() == 30 && orders.getSpecialTotal() == 10);
        CHECK(orders.getBonus() == 0);
    }
    else if (scenario == "special_combo")
    {
        // 特殊奖励和连单独立累计，重复预检不会得分。
        orders.addOrder(Order(salad, 90, 10, OrderKind::rush));
        orders.addOrder(Order(salad, 100, 10, OrderKind::vip));
        add(plate);
        CHECK(orders.inspect(plate).status == DishStatus::ready);
        CHECK(orders.getScore() == 0);
        CHECK(deliver() == DeliveryResult::success);
        CHECK(orders.getLastSpecialBonus() == 10);
        add(plate);
        CHECK(deliver() == DeliveryResult::success);
        CHECK(orders.getScore() == 50);
        CHECK(orders.getBonus() == 5 && orders.getSpecialTotal() == 25);
        orders.reset();
        CHECK(orders.getSpecialTotal() == 0 && orders.getLastSpecialBonus() == 0);
        CHECK(orders.getScore() == 0 && orders.getBonus() == 0);
    }
    else if (scenario == "special_failure")
    {
        orders.addOrder(Order(salad, 30, 10, OrderKind::vip));
        add(plate, potato);
        CHECK(deliver() == DeliveryResult::wrongDish);
        CHECK(orders.getSpecialTotal() == 0 && orders.getScore() == 0);
        orders.update(30);
        plate.clear();
        add(plate);
        CHECK(deliver() == DeliveryResult::expired);
        CHECK(orders.getSpecialTotal() == 0 && orders.getScore() == 0);
    }
    else
        return 2;
    return 0;
}
