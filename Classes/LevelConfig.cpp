#include "LevelConfig.h"

namespace
{
    using Type = IngredientType;
    using State = IngredientState;

    const LevelConfig kFirstLevel{
        "街角小店",
        180.0f,
        30, 2, 3.0f,
        {
            "##########",
            "#I.C..H..#",
            "#........#",
            "#..BBBB..#",
            "#..BBBB..#",
            "#........#",
            "#WS...P.O#",
            "##########",
        },
        {
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 90.0f, 10},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 120.0f, 20},
            {Recipe("拼盘", {{Type::potato, State::cooked},
                             {Type::vegetable, State::chopped}}), 180.0f, 30},
        },
    };

    const LevelConfig kSecondLevel{
        "繁忙餐厅",
        150.0f,
        50, 2, 4.0f,
        {
            "###########",
            "#I...H...O#",
            "#.........#",
            "#.S.......#",
            "#..BBBBB..#",
            "#.........#",
            "#.........#",
            "#C...W...P#",
            "###########",
        },
        {
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 90.0f, 10, 0, OrderKind::rush},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 120.0f, 20},
            {Recipe("拼盘", {{Type::potato, State::cooked},
                             {Type::vegetable, State::chopped}}), 150.0f, 30},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 105.0f, 20, 30.0f},
        },
    };

    // H、J 各自绑定一台炉子。订单按到达时刻升序排列。
    const Recipe hotDuo("双烤餐", {{Type::potato, State::cooked}, {Type::meat, State::cooked}});
    const LevelConfig kThirdLevel{
        "双炉晚宴",
        140.0f, 80, 3, 4.0f,
        {
            "############",
            "#.H..I...J.#",
            "#..........#",
            "#....B.....#",
            "#C...B....P#",
            "#....B.....#",
            "#....S.....#",
            "#W........O#",
            "############",
        },
        {
            {hotDuo, 95, 40},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 65, 20, 12},
            {hotDuo, 108, 40, 32, OrderKind::vip},
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 60, 10, 55},
        },
    };

    const LevelConfig workshop{
        "流动厨房",
        180, 75, 2, 5.0f,
        {
            "############",
            "#I........C#",
            "#..........#",
            "#.BBB......#",
            "#....H....W#",
            "#..S.......#",
            "#......BBB.#",
            "#X.........#",
            "#.....P...O#",
            "############",
        },
        {
            {Recipe("土豆泥", {{Type::potato, State::mashed}}), 100, 30, 0, OrderKind::vip},
            {Recipe("沙拉", {{Type::vegetable, State::chopped}}), 80, 10, 0, OrderKind::rush},
            {Recipe("肉排", {{Type::meat, State::cooked}}), 100, 20, 15},
            {Recipe("肉排配薯泥", {{Type::meat, State::cooked},
                                    {Type::potato, State::mashed}}), 145, 50, 35}
        },
        25.0f
    };
}

const LevelConfig& configFor(int n)
{
    if (n == 4) return workshop;
    return n == 3 ? kThirdLevel : (n == 2 ? kSecondLevel : kFirstLevel);
}
