#pragma once
#include "cocos2d.h"

namespace InputController
{
    char command(cocos2d::EventKeyboard::KeyCode code);
    std::string controlHint(std::string text);
}
