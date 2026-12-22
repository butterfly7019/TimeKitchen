#include "DeliveryStation.h"

DeliveryResult DeliveryStation::deliver(Plate& plate, OrderManager& manager) const
{
    const auto reject = [&manager](DeliveryResult reason) {
        if (reason == DeliveryResult::wrongDish) ++manager.wrongCount;
        manager.breakCombo();
        return reason;
    };

    if (plate.getIngredientCount() == 0)
    {
        return reject(DeliveryResult::emptyPlate);
    }
    for (const auto& item : plate.getIngredients())
    {
        if (!item)
        {
            return reject(DeliveryResult::wrongDish);
        }
        if (item->getState() == IngredientState::burnt)
        {
            return reject(DeliveryResult::burnt);
        }
    }

    if (manager.completeOrder(plate))
    {
        return DeliveryResult::success;
    }
    if (manager.matchesExpiredOrder(plate))
    {
        return reject(DeliveryResult::expired);
    }
    return reject(manager.getOrders().empty() ? DeliveryResult::noOrder
                                              : DeliveryResult::wrongDish);
}
