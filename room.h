#pragma once

#include <string>

struct room
{
    int number = 0;
    std::string type;
    int capacity = 0;
    double price = 0;
    bool available = true;
};
