QT += widgets
TEMPLATE = app
TARGET = adm_people_hotel
CONFIG += c++17
CONFIG -= console app_bundle
win32-msvc*: QMAKE_CXXFLAGS += /utf-8
SOURCES += gui.cpp guestbook.cpp hotelbook.cpp
HEADERS += guest.h guestbook.h room.h stay.h hotelbook.h
