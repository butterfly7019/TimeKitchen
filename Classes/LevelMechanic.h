#pragma once
#include <memory>

class KitchenMap;

class LevelMechanic
{
public:
    virtual ~LevelMechanic() = default;
    // 返回本次更新是否发生过换位，包括跨过多个周期的情况。
    virtual bool update(KitchenMap& map, float dt) = 0;
    virtual float secondsToShift() const = 0;
    static std::unique_ptr<LevelMechanic> create(float interval);
};
