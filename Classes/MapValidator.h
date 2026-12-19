#pragma once

#include "KitchenMap.h"

class MapValidator
{
public:
    // 返回空字符串表示可玩，否则返回可直接展示的原因。
    static std::string check(const KitchenMap& map, int level);
};
