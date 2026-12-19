#include <iostream>
#include <memory>
#include <string>

#include "DeliveryStation.h"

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
        // 空盘、无订单、错单和烧焦均不得得分，交付失败后保留食材。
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
    else
        return 2;
    return 0;
}
