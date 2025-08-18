QT       += core gui widgets multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11
CONFIG += console

# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += \
    $$PWD/include \

SOURCES += \
    src/Conver.cpp \
    src/IODevice.cpp \
    src/Terminal.cpp \
    src/Remote.cpp \
    src/SpyMachine.cpp \
    src/HttpServer.cpp \
    src/ICReader.cpp \
    src/ICReaderHandler.cpp \
    src/Scan.cpp \
    src/Serial.cpp \
    src/Log_Message.cpp \
    src/main.cpp \
    src/widget.cpp \
    src/aspeakerthread.cpp

HEADERS += \
    include/Convert.h \
    include/IODevice.h \
    include/Terminal.h \
    include/Remote.h \
    include/SpyMachine.h \
    include/HttpServer.h \
    include/ICReader.h \
    include/ICReaderHandler.h \
    include/Scan.h \
    include/Serial.h \
    include/Log_Message.h \
    include/widget.h \
    include/aspeakerthread.h

FORMS += \
    widget.ui

RESOURCES += \
    image.qrc

QMAKE_LFLAGS += -Wl,-rpath=./ArtcLib
LIBS += -LArtcLib -liconv -lssl -lcrypto -lpthread -lPocoJSON -lPocoNet -lPocoUtil -lPocoFoundation -lPocoXML -lmsc_rk -ldl
#DESTDIR += /data

QMAKE_POST_LINK += $(shell bash cs_ctags.sh)

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
