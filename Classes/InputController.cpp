#include "InputController.h"

using cocos2d::EventKeyboard;

namespace InputController
{
std::string controlHint(std::string text)
{
    if (text.compare(0, 3, "P2 ") == 0)
    {
        auto pos = text.find(" F");
        if (pos != std::string::npos) text.replace(pos, 2, " 右Shift");
        pos = text.find(" G");
        if (pos != std::string::npos) text.replace(pos, 2, " /");
    }
    return text;
}

char command(EventKeyboard::KeyCode code)
{
    using K = EventKeyboard::KeyCode;
    switch (code)
    {
    case K::KEY_U:
    case K::KEY_CAPITAL_U:
        return 'U';
    case K::KEY_N:
    case K::KEY_CAPITAL_N:
        return 'N';
    case K::KEY_H:
    case K::KEY_CAPITAL_H:
        return 'H';
    case K::KEY_SPACE:
        return ' ';
    case K::KEY_KP_ENTER:
    case K::KEY_ENTER:
        return '\r';
    case K::KEY_CAPITAL_W:
    case K::KEY_W:
        return 'W';
    case K::KEY_CAPITAL_A:
    case K::KEY_A:
        return 'A';
    case K::KEY_CAPITAL_S:
    case K::KEY_S:
        return 'S';
    case K::KEY_CAPITAL_D:
    case K::KEY_D:
        return 'D';
    case K::KEY_CAPITAL_E:
    case K::KEY_E:
        return 'E';
    case K::KEY_CAPITAL_P:
    case K::KEY_P:
        return 'P';
    case K::KEY_CAPITAL_Q:
    case K::KEY_Q:
        return 'Q';
    case K::KEY_CAPITAL_R:
    case K::KEY_R:
        return 'R';
    case K::KEY_CAPITAL_M:
    case K::KEY_M:
        return 'M';
    case K::KEY_1:
        return '1';
    case K::KEY_2:
        return '2';
    case K::KEY_3:
        return '3';
    case K::KEY_UP_ARROW:
        return 'i';
    case K::KEY_LEFT_ARROW:
        return 'j';
    case K::KEY_DOWN_ARROW:
        return 'k';
    case K::KEY_RIGHT_ARROW:
        return 'l';
    // 保留原指令字符和 F/G，避免改变 GameManager 的双人路由。
    case K::KEY_RIGHT_SHIFT:
    case K::KEY_PERIOD:
    case K::KEY_CAPITAL_F:
    case K::KEY_F:
        return 'f';
    case K::KEY_SLASH:
    case K::KEY_CAPITAL_G:
    case K::KEY_G:
        return 'g';
    case K::KEY_7:
        return '7';
    case K::KEY_8:
        return '8';
    case K::KEY_9:
        return '9';
    case K::KEY_4:
        return '4';
    case K::KEY_5:
        return '5';
    case K::KEY_CAPITAL_L:
    case K::KEY_L:
        return 'L';
    case K::KEY_CAPITAL_B:
    case K::KEY_B:
        return 'B';
    case K::KEY_CAPITAL_T:
    case K::KEY_T:
        return 'T';
    case K::KEY_CAPITAL_V:
    case K::KEY_V:
        return 'V';
    case K::KEY_CAPITAL_Y:
    case K::KEY_Y:
        return 'Y';
    default:
        return 0;
    }
}
}
