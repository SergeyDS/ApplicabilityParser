QT += core gui widgets sql

CONFIG += c++17

TARGET = ApplicabilityParser
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    datastore.cpp \
    jsonparser.cpp \
    postgresmanager.cpp

HEADERS += \
    mainwindow.h \
    datamodels.h \
    datastore.h \
    jsonparser.h \
    postgresmanager.h

DISTFILES += \
    .gitignore
