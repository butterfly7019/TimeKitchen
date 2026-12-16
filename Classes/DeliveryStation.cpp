#include "DeliveryStation.h"

DeliveryResult DeliveryStation::deliver(Plate& plate, OrderManager& manager) const
{
    if (plate.getIngredientCount() == 0)
        return DeliveryResult::emptyPlate;
    for (const auto& item : plate.getIngredients())
        if (item && item->getState() == IngredientState::burnt)
            return DeliveryResult::burnt;
    if (manager.getOrders().empty())
        return DeliveryResult::noOrder;
    return manager.completeOrder(plate) ?
        DeliveryResult::success : DeliveryResult::wrongDish;
}
