#include "hotelbook.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace
{
int dateKey(const std::string& date)
{
    if (date.size() != 10 || date[2] != '.' || date[5] != '.')
        throw std::invalid_argument("Введите дату в формате ДД.ММ.ГГГГ.");
    for (size_t i = 0; i < date.size(); ++i) {
        if (i != 2 && i != 5 && (date[i] < '0' || date[i] > '9'))
            throw std::invalid_argument("Некорректная дата.");
    }
    int day = std::stoi(date.substr(0, 2));
    int month = std::stoi(date.substr(3, 2));
    int year = std::stoi(date.substr(6));
    bool leap = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    int days[] = {31, leap ? 29 : 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > days[month - 1])
        throw std::invalid_argument("Некорректная дата.");
    return year * 10000 + month * 100 + day;
}

void validateRoom(const room& item)
{
    if (item.number < 1 || item.capacity < 1 || !std::isfinite(item.price) || item.price <= 0 ||
        item.type.find_first_not_of(" \t") == std::string::npos ||
        item.type.find_first_of("\r\n") != std::string::npos)
        throw std::invalid_argument("Проверьте номер, тип, вместимость и стоимость комнаты.");
}

void validateStay(const stay& item, const room& place)
{
    if (item.guestId < 1 || item.people < 1 || item.people > place.capacity)
        throw std::invalid_argument("Проверьте гостя и количество проживающих: превышать вместимость нельзя.");
    if (dateKey(item.checkOut) <= dateKey(item.checkIn))
        throw std::invalid_argument("Дата выезда должна быть позже даты заезда.");
    if (item.active) {
        if (!place.available || !item.actualCheckOut.empty())
            throw std::invalid_argument("Некорректный статус проживания.");
    } else if (dateKey(item.actualCheckOut) < dateKey(item.checkIn)) {
        throw std::invalid_argument("Фактический выезд не может быть раньше заезда.");
    }
}
}

hotelbook::hotelbook(std::filesystem::path fileName)
    : fileName(std::move(fileName))
{
}

void hotelbook::load(const guestbook& guests)
{
    if (!std::filesystem::exists(fileName)) {
        rooms.clear();
        stays.clear();
        return;
    }
    std::ifstream input(fileName);
    std::vector<room> newRooms;
    std::vector<stay> newStays;
    std::string line;
    if (!std::getline(input, line) || line != "HOTEL1")
        throw std::runtime_error("Повреждён заголовок файла отеля.");
    while (std::getline(input, line)) {
        std::istringstream row(line);
        char kind;
        if (!(row >> kind))
            throw std::runtime_error("Повреждён файл отеля.");
        if (kind == 'R') {
            room item;
            if (!(row >> item.number >> std::quoted(item.type) >> item.capacity >> item.price >> item.available)
                || !(row >> std::ws).eof())
                throw std::runtime_error("Повреждена запись номера.");
            validateRoom(item);
            for (const auto& other : newRooms) {
                if (other.number == item.number)
                    throw std::runtime_error("В файле повторяется номер комнаты.");
            }
            newRooms.push_back(item);
        } else if (kind == 'S') {
            stay item;
            if (!(row >> item.guestId >> item.roomNumber >> std::quoted(item.checkIn)
                      >> std::quoted(item.checkOut) >> item.people >> item.active
                      >> std::quoted(item.actualCheckOut)) || !(row >> std::ws).eof())
                throw std::runtime_error("Повреждена запись проживания.");
            newStays.push_back(item);
        } else {
            throw std::runtime_error("Неизвестная запись файла отеля.");
        }
    }
    if (!input.eof() || input.bad())
        throw std::runtime_error("Ошибка чтения файла отеля.");
    for (const auto& item : newStays) {
        const room* place = nullptr;
        for (const auto& other : newRooms) {
            if (other.number == item.roomNumber)
                place = &other;
        }
        if (!place)
            throw std::runtime_error("Номер из записи проживания не найден.");
        validateStay(item, *place);
        if (item.active) {
            if (!guests.findById(item.guestId))
                throw std::runtime_error("Проживающий гость не найден.");
            for (const auto& other : newStays) {
                if (&other != &item && other.active &&
                    (other.roomNumber == item.roomNumber || other.guestId == item.guestId))
                    throw std::runtime_error("Повторное активное заселение.");
            }
        }
    }
    rooms.swap(newRooms);
    stays.swap(newStays);
}

void hotelbook::save(const std::vector<room>& newRooms, const std::vector<stay>& newStays) const
{
    auto temp = fileName;
    temp += ".tmp";
    std::ofstream output(temp);
    output << "HOTEL1\n" << std::setprecision(std::numeric_limits<double>::max_digits10);
    for (const auto& item : newRooms)
        output << "R " << item.number << ' ' << std::quoted(item.type) << ' '
               << item.capacity << ' ' << item.price << ' ' << item.available << '\n';
    for (const auto& item : newStays)
        output << "S " << item.guestId << ' ' << item.roomNumber << ' '
               << std::quoted(item.checkIn) << ' ' << std::quoted(item.checkOut) << ' '
               << item.people << ' ' << item.active << ' ' << std::quoted(item.actualCheckOut) << '\n';
    output.close();
    if (!output)
        throw std::runtime_error("Не удалось записать файл отеля.");
    std::filesystem::rename(temp, fileName);
}

const std::vector<room>& hotelbook::allRooms() const
{
    return rooms;
}

const std::vector<stay>& hotelbook::allStays() const
{
    return stays;
}

const room* hotelbook::findRoom(int number) const
{
    for (const auto& item : rooms) {
        if (item.number == number)
            return &item;
    }
    return nullptr;
}

const stay* hotelbook::activeRoom(int number) const
{
    for (const auto& item : stays) {
        if (item.roomNumber == number && item.active)
            return &item;
    }
    return nullptr;
}

const stay* hotelbook::activeGuest(int id) const
{
    for (const auto& item : stays) {
        if (item.guestId == id && item.active)
            return &item;
    }
    return nullptr;
}

std::string hotelbook::status(const room& item) const
{
    if (activeRoom(item.number))
        return "занят";
    return item.available ? "свободен" : "недоступен";
}

void hotelbook::addRoom(room item)
{
    validateRoom(item);
    if (findRoom(item.number))
        throw std::invalid_argument("Такой номер уже существует.");
    auto records = rooms;
    records.push_back(item);
    save(records, stays);
    rooms.swap(records);
}

void hotelbook::setAvailable(int number, bool available)
{
    if (activeRoom(number))
        throw std::invalid_argument("Нельзя изменить доступность занятого номера.");
    auto records = rooms;
    for (auto& item : records) {
        if (item.number == number) {
            item.available = available;
            save(records, stays);
            rooms.swap(records);
            return;
        }
    }
    throw std::invalid_argument("Номер не найден.");
}

void hotelbook::checkIn(const guestbook& guests, stay item)
{
    if (!guests.findById(item.guestId))
        throw std::invalid_argument("Гость не найден.");
    const room* place = findRoom(item.roomNumber);
    if (!place)
        throw std::invalid_argument("Номер не найден.");
    if (!place->available || activeRoom(place->number))
        throw std::invalid_argument("Номер не свободен.");
    if (activeGuest(item.guestId))
        throw std::invalid_argument("Этот гость уже проживает в отеле.");
    item.active = true;
    item.actualCheckOut.clear();
    validateStay(item, *place);
    auto records = stays;
    records.push_back(item);
    save(rooms, records);
    stays.swap(records);
}

void hotelbook::extend(int number, const std::string& date)
{
    auto records = stays;
    for (auto& item : records) {
        if (item.roomNumber == number && item.active) {
            if (dateKey(date) <= dateKey(item.checkOut))
                throw std::invalid_argument("Новая дата должна быть позже текущей даты выезда.");
            item.checkOut = date;
            save(rooms, records);
            stays.swap(records);
            return;
        }
    }
    throw std::invalid_argument("В номере нет проживающих.");
}

void hotelbook::checkOut(int number, const std::string& date)
{
    auto records = stays;
    for (auto& item : records) {
        if (item.roomNumber == number && item.active) {
            if (dateKey(date) < dateKey(item.checkIn))
                throw std::invalid_argument("Выезд не может быть раньше заезда.");
            item.active = false;
            item.actualCheckOut = date;
            save(rooms, records);
            stays.swap(records);
            return;
        }
    }
    throw std::invalid_argument("В номере нет проживающих.");
}
