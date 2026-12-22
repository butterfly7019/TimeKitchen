#include "LevelMechanic.h"
#include "KitchenMap.h"

namespace
{
class StaticKitchen final : public LevelMechanic
{
  public:
    bool update(KitchenMap&, float) override { return false; }
    float secondsToShift() const override { return 0; }
};

class MovingKitchen final : public LevelMechanic
{
  public:
    explicit MovingKitchen(float seconds) : interval(seconds), remaining(seconds) {}

    bool update(KitchenMap& map, float dt) override
    {
        remaining -= dt;
        if (remaining > 0) return false;
        do
        {
            map.shiftStations();
            remaining += interval;
        } while (remaining <= 0);
        return true;
    }

    float secondsToShift() const override { return remaining; }

  private:
    const float interval;
    float remaining;
};
}

std::unique_ptr<LevelMechanic> LevelMechanic::create(float interval)
{
    if (interval > 0) return std::make_unique<MovingKitchen>(interval);
    return std::make_unique<StaticKitchen>();
}
