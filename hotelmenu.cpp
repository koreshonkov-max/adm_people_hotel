#include "hotelmenu.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <cmath>

std::string readLine(const std::string& prompt);
int readId();
void show(const std::vector<guest>& records);

namespace
{
int readNumber(const std::string& prompt)
{
    std::istringstream input(readLine(prompt));
    int number;
    if (!(input >> number) || number < 1 || !(input >> std::ws).eof())
        throw std::invalid_argument("Введите положительное целое число.");
    return number;
}

double readPrice()
{
    std::istringstream input(readLine("Цена за сутки (руб.): "));
    double price;
    if (!(input >> price) || !std::isfinite(price) || price <= 0 || !(input >> std::ws).eof())
        throw std::invalid_argument("Введите положительную стоимость. Дробная часть через точку.");
    return price;
}

void showRooms(const hotelbook& hotel)
{
    std::string filter = readLine("Все — 0, свободные — 1, занятые — 2, недоступные — 3: ");
    if (filter != "0" && filter != "1" && filter != "2" && filter != "3")
        throw std::invalid_argument("Выберите пункт от 0 до 3.");
    int count = 0;
    for (const auto& item : hotel.allRooms()) {
        std::string status = hotel.status(item);
        if (filter == "0" || (filter == "1" && status == "свободен") ||
            (filter == "2" && status == "занят") || (filter == "3" && status == "недоступен")) {
            std::cout << "№" << item.number << " | " << item.type << " | мест: " << item.capacity
                      << " | " << std::fixed << std::setprecision(2) << item.price << " руб./сутки | "
                      << status << '\n';
            ++count;
        }
    }
    std::cout << "Количество номеров: " << count << '\n';
}

void showStays(const guestbook& guests, const hotelbook& hotel, bool activeOnly)
{
    size_t count = 0;
    long long people = 0;
    for (const auto& item : hotel.allStays()) {
        if (activeOnly && !item.active)
            continue;
        const guest* person = guests.findById(item.guestId);
        std::cout << "Гость №" << item.guestId << " — "
                  << (person ? person->fullName : "карточка удалена")
                  << " | номер " << item.roomNumber << " | " << item.checkIn << " — " << item.checkOut
                  << " | человек: " << item.people << " | "
                  << (item.active ? "проживает" : "выехал " + item.actualCheckOut) << '\n';
        ++count;
        if (item.active)
            people += item.people;
    }
    std::cout << "Записей: " << count << "\nПроживающих сейчас: " << people << '\n';
}
}

void hotelMenu()
{
    std::cout << "6. Добавить номер\n7. Список номеров\n8. Изменить доступность номера\n"
                 "9. Заселить гостя\n10. Продлить проживание\n11. Оформить выезд\n"
                 "12. Проживающие сейчас\n13. Поиск гостя по номеру комнаты\n"
                 "14. История проживания\n15. Статистика\n0. Выход\n";
}

bool hotelAction(const std::string& choice, const guestbook& guests, hotelbook& hotel)
{
    if (choice == "6") {
        room item;
        item.number = readNumber("Номер комнаты: ");
        item.type = readLine("Тип номера: ");
        item.capacity = readNumber("Вместимость: ");
        item.price = readPrice();
        hotel.addRoom(item);
        std::cout << "Номер добавлен.\n";
    } else if (choice == "7") {
        showRooms(hotel);
    } else if (choice == "8") {
        int number = readNumber("Номер комнаты: ");
        std::string answer = readLine("Сделать доступным — 1, недоступным — 0: ");
        if (answer != "0" && answer != "1")
            throw std::invalid_argument("Введите 0 или 1.");
        hotel.setAvailable(number, answer == "1");
        std::cout << "Статус изменён.\n";
    } else if (choice == "9") {
        stay item;
        item.guestId = readId();
        item.roomNumber = readNumber("Номер комнаты: ");
        item.checkIn = readLine("Дата заезда (ДД.ММ.ГГГГ): ");
        item.checkOut = readLine("Дата выезда (ДД.ММ.ГГГГ): ");
        item.people = readNumber("Количество проживающих: ");
        hotel.checkIn(guests, item);
        std::cout << "Гость заселён.\n";
    } else if (choice == "10") {
        int number = readNumber("Номер комнаты: ");
        hotel.extend(number, readLine("Новая дата выезда (ДД.ММ.ГГГГ): "));
        std::cout << "Проживание продлено.\n";
    } else if (choice == "11") {
        int number = readNumber("Номер комнаты: ");
        hotel.checkOut(number, readLine("Фактическая дата выезда (ДД.ММ.ГГГГ): "));
        std::cout << "Выезд оформлен.\n";
    } else if (choice == "12") {
        showStays(guests, hotel, true);
    } else if (choice == "13") {
        int number = readNumber("Номер комнаты: ");
        if (!hotel.findRoom(number))
            throw std::invalid_argument("Номер не найден.");
        const stay* item = hotel.activeRoom(number);
        if (!item) {
            std::cout << "В номере нет проживающих.\n";
        } else {
            const guest* person = guests.findById(item->guestId);
            if (person)
                show({*person});
        }
    } else if (choice == "14") {
        showStays(guests, hotel, false);
    } else if (choice == "15") {
        long long people = 0;
        size_t active = 0, free = 0, occupied = 0, unavailable = 0;
        for (const auto& item : hotel.allStays()) {
            if (item.active) {
                people += item.people;
                ++active;
            }
        }
        for (const auto& item : hotel.allRooms()) {
            if (hotel.activeRoom(item.number))
                ++occupied;
            else if (item.available)
                ++free;
            else
                ++unavailable;
        }
        std::cout << "Всего гостей в базе: " << guests.all().size()
                  << "\nАктивных карточек проживания: " << active
                  << "\nПроживающих сейчас (человек): " << people
                  << "\nВсего номеров: " << hotel.allRooms().size()
                  << "\nСвободных: " << free << "\nЗанятых: " << occupied
                  << "\nНедоступных: " << unavailable << '\n';
    } else {
        return false;
    }
    return true;
}
