QT       += core gui charts webenginewidgets widgets network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

QMAKE_PROJECT_DEPTH = 0

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    bridge.cpp \
    customwidge.cpp \
    detaileduserinfo.cpp \
    main.cpp \
    mainwindow.cpp \
    network.cpp \
    login.cpp \
    doc.cpp


HEADERS += \
    bridge.h \
    customwidge.h \
    detaileduserinfo.h \
    mainwindow.h \
    network.h \
    login.h \
    doc.h

FORMS += \
    detaileduserinfo.ui \
    mainwindow.ui \
    login.ui \
    doc.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    logo.qrc \
    map.qrc

# DISTFILES += \
