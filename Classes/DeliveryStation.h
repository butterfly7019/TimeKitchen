#pragma once

#include "OrderManager.h"

enum class DeliveryResult
{
    success,
    emptyPlate,
    burnt,
    noOrder,
    wrongDish,
    expired
};

class DeliveryStation
{
public:
    // 交付失败时中断连击，并保留餐盘及其中的食材。
    DeliveryResult deliver(Plate& plate, OrderManager& manager) const;
};
