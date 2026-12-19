#pragma once

enum class OrderKind { normal, rush, vip };

// 订单只提供时间信息，奖励策略不持有订单，也不直接修改玩家分数。
class RewardPolicy
{
public:
    virtual ~RewardPolicy() = default;
    virtual int bonus(float remaining, float duration) const = 0;
    static const RewardPolicy& forKind(OrderKind kind);
};
