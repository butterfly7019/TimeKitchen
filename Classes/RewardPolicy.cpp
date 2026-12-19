#include "RewardPolicy.h"

namespace
{
    class NormalReward final : public RewardPolicy
    {
    public:
        int bonus(float, float) const override { return 0; }
    };

    class RushReward final : public RewardPolicy
    {
    public:
        int bonus(float remaining, float duration) const override
        {
            constexpr int kRushBonus = 10;
            return remaining > duration / 2.0f ? kRushBonus : 0;
        }
    };

    class VipReward final : public RewardPolicy
    {
    public:
        int bonus(float remaining, float duration) const override
        {
            // 跨过每个四分之一时限时降一档，最后一档仍可获得基础分。
            constexpr int kStep = 5;
            const float quarter = duration / 4.0f;
            if (remaining > 3 * quarter) return 3 * kStep;
            if (remaining > 2 * quarter) return 2 * kStep;
            if (remaining > quarter) return kStep;
            return 0;
        }
    };
}

const RewardPolicy& RewardPolicy::forKind(OrderKind kind)
{
    // 无状态规则可以共享，订单复制或从容器中移除时无需转移策略所有权。
    static const NormalReward normal;
    static const RushReward rush;
    static const VipReward vip;
    switch (kind)
    {
    case OrderKind::rush: return rush;
    case OrderKind::vip: return vip;
    case OrderKind::normal: return normal;
    }
    return normal;
}
