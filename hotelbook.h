#pragma once

#include "guestbook.h"
#include "room.h"
#include "stay.h"

class hotelbook
{
public:
    explicit hotelbook(std::filesystem::path fileName);
    void load(const guestbook& guests);
    const std::vector<room>& allRooms() const;
    const std::vector<stay>& allStays() const;
    const room* findRoom(int number) const;
    const stay* activeRoom(int number) const;
    const stay* activeGuest(int id) const;
    std::string status(const room& item) const;
    void addRoom(room item);
    void setAvailable(int number, bool available);
    void checkIn(const guestbook& guests, stay item);
    void extend(int number, const std::string& date);
    void checkOut(int number, const std::string& date);

private:
    std::filesystem::path fileName;
    std::vector<room> rooms;
    std::vector<stay> stays;
    void save(const std::vector<room>& newRooms, const std::vector<stay>& newStays) const;
};
