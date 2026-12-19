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
    // 交付失败时中断连击，调用方根据结果决定回收或退还餐盘。
    DeliveryResult deliver(Plate& plate, OrderManager& manager) const;
};
