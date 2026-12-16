#include "DeliveryStation.h"

DeliveryResult DeliveryStation::deliver(Plate& plate, OrderManager& manager) const
{
    if (plate.getIngredientCount() == 0)
    {
        return DeliveryResult::emptyPlate;
    }

    for (const auto& item : plate.getIngredients())
    {
        if (item && item->getState() == IngredientState::burnt)
        {
            return DeliveryResult::burnt;
        }
    }

    // 同一道菜还有有效订单时，优先结算有效订单。
    if (manager.completeOrder(plate))
    {
        return DeliveryResult::success;
    }

    if (manager.matchesExpiredOrder(plate))
    {
        return DeliveryResult::expired;
    }

    return manager.getOrders().empty()
        ? DeliveryResult::noOrder
        : DeliveryResult::wrongDish;
}
