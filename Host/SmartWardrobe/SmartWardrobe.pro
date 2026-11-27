QT       += core gui widgets serialport

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET   = SmartWardrobe
TEMPLATE = app

# This Qt 5.14.2 MinGW install ships release libraries only (no libQt5*d.a),
# so a Debug configuration cannot link. Force release for every build config,
# including the "CONFIG+=debug" that Qt Creator passes in.
CONFIG(debug, debug|release) {
    CONFIG -= debug
    CONFIG += release
}

CONFIG  += c++11
DEFINES += QT_DEPRECATED_WARNINGS

INCLUDEPATH += src

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/telemetry.cpp \
    src/logicengine.cpp \
    src/widgets.cpp \
    src/linechart.cpp \
    src/monitorpage.cpp \
    src/chartpage.cpp \
    src/commpage.cpp

HEADERS += \
    src/mainwindow.h \
    src/telemetry.h \
    src/logicengine.h \
    src/widgets.h \
    src/linechart.h \
    src/monitorpage.h \
    src/chartpage.h \
    src/commpage.h

RESOURCES += resources/resources.qrc
