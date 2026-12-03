TEMPLATE = app
TARGET = adm_people_hotel_console
CONFIG += console c++17
CONFIG -= qt app_bundle
win32-msvc*: QMAKE_CXXFLAGS += /utf-8

SOURCES += main.cpp guestbook.cpp hotelbook.cpp hotelmenu.cpp
HEADERS += guest.h guestbook.h room.h stay.h hotelbook.h hotelmenu.h
