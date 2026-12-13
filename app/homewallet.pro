#-------------------------------------------------
# Home Wallet
# Copyright 2023 Mikhail Y. Zvyozdochkin aka DarkHobbit <pub@zvyozdochkin.ru>
# This program is free software; you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation; either version 2 of the License, or
# (at your option) any later version. See COPYING file for more details.
#
# Project created by QtCreator 2023-12-30T12:45:59
#-------------------------------------------------

QT       += core gui

contains(QMAKE_CXX, g++) {
lessThan(QT_MAJOR_VERSION, 6) {
    # For older GCCs, such as gcc 4.7.2, also work on modern gcc,
    # but don't work on Mac with clang 7.0.2 aka 700.1.81 and Qt6 (requires C++17)
    # QMAKE_CXXFLAGS += -std=c++0x -fpermissive
}
}

include(../core/core.pri)
include(../model/model.pri)

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
greaterThan(QT_MAJOR_VERSION, 5): QT += core5compat

TARGET = homewallet
TEMPLATE = app


SOURCES += \
    aboutdialog.cpp \
    accountdialog.cpp \
    aliasdialog.cpp \
    categoryorganizerwindow.cpp \
    currencywindow.cpp \
    formatsgui/adddefaultunitdialog.cpp \
    formatsgui/preimporthbguihelper.cpp \
    helpers.cpp \
    languageselectdialog.cpp \
    logwindow.cpp \
    main.cpp \
    mainwindow.cpp \
    miscdialogs.cpp \
    progresswindow.cpp \
    reports.cpp \
    settingsdialog.cpp \
    formatsgui/exportdialog.cpp \
    formatsgui/postimportdialog.cpp \
    simpledictdialog.cpp \
    simplereportdialog.cpp \
    subcategorydialog.cpp \

HEADERS  += \
    aboutdialog.h \
    accountdialog.h \
    aliasdialog.h \
    categoryorganizerwindow.h \
    currencywindow.h \
    formatsgui/adddefaultunitdialog.h \
    formatsgui/preimporthbguihelper.h \
    helpers.h \
    languageselectdialog.h \
    logwindow.h \
    mainwindow.h \
    miscdialogs.h \
    progresswindow.h \
    reports.h \
    settingsdialog.h \
    formatsgui/exportdialog.h \
    formatsgui/postimportdialog.h \
    simpledictdialog.h \
    simplereportdialog.h \
    subcategorydialog.h \

FORMS    += \
    aboutdialog.ui \
    aliasdialog.ui \
    categoryorganizerwindow.ui \
    currencywindow.ui \
    formatsgui/adddefaultunitdialog.ui \
    languageselectdialog.ui \
    logwindow.ui \
    mainwindow.ui \
    progresswindow.ui \
    settingsdialog.ui \
    formatsgui/exportdialog.ui \
    formatsgui/postimportdialog.ui \
    simpledictdialog.ui \
    simplereportdialog.ui \
    subcategorydialog.ui \

unix { 
    OBJECTS_DIR = .obj
    UI_DIR = .ui
    MOC_DIR = .moc
}

TRANSLATIONS += \
    ../translations/homewallet_ru_RU.ts \


exists( $$dirname(QMAKE_QMAKE)/lrelease-qt4 ) {
      tr.commands = $$dirname(QMAKE_QMAKE)/lrelease-qt4  $$_PRO_FILE_
} else:exists( $$dirname(QMAKE_QMAKE)/lrelease-qt5 ) {
      tr.commands = $$dirname(QMAKE_QMAKE)/lrelease-qt5  $$_PRO_FILE_
} else:exists( $$dirname(QMAKE_QMAKE)/lrelease-qt6 ) {
      tr.commands = $$dirname(QMAKE_QMAKE)/lrelease-qt6  $$_PRO_FILE_
} else {
      tr.commands = $$dirname(QMAKE_QMAKE)/lrelease  $$_PRO_FILE_
}
    
QMAKE_EXTRA_TARGETS += tr
POST_TARGETDEPS += tr

RESOURCES += \
    homewallet.qrc
