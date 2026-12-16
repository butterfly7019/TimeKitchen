
#pragma once

#include "WorkStation.h"

class CookingStation : public WorkStation
{
private:
    // 已经加热的时间
    float elapsedTime;

    // 加热至熟食所需时间
    float cookingDuration;

    // 熟食后继续加热多久会烧焦
    float burningDuration;

    // 是否正在加热
    bool isHeating;

public:
    // 构造函数
    CookingStation();
    std::unique_ptr<Ingredient> takeIngredient() override;

    // 开始加热
    bool process(IngredientRuleManager& ruleManager) override;

    // 每帧更新加热状态
    void update(float dt, IngredientRuleManager& ruleManager);

    // 获取当前加热进度
    float getProgress() const;

    // 返回距离烧焦的剩余时间，未加热时返回 0。
    float getTimeUntilBurn() const;

    // 判断是否正在加热
    bool getIsHeating() const;
};


