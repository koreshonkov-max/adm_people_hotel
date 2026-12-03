#pragma once

#include <string>

struct stay
{
    int guestId = 0;
    int roomNumber = 0;
    std::string checkIn;
    std::string checkOut;
    int people = 0;
    bool active = true;
    std::string actualCheckOut;
};
