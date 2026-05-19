QT       += core gui opengl openglwidgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = GCodeViewer
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    gcodeparser.cpp \
    glwidget.cpp \
    stlloader.cpp

HEADERS += \
    mainwindow.h \
    gcodeparser.h \
    glwidget.h \
    stlloader.h

RESOURCES +=

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
