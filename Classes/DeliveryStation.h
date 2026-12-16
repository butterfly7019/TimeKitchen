#pragma once
#include "OrderManager.h"

enum class DeliveryResult
{
    success, emptyPlate, burnt, noOrder, wrongDish, expired
};

// 出餐处理整盘菜，不占用 WorkStation 的单份食材槽。
class DeliveryStation
{
public:
    DeliveryResult deliver(Plate& plate, OrderManager& manager) const;
};
