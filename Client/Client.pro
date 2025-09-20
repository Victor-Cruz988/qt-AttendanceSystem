QT       += core gui network

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

INCLUDEPATH += D:\environment\opencv452\include
INCLUDEPATH += D:\environment\opencv452\include\opencv2
INCLUDEPATH += D:\environment\SeetaFace\include
INCLUDEPATH += D:\environment\SeetaFace\include\seeta

LIBS += D:\environment\opencv452\x64\mingw\lib\libopencv* \
        D:\environment\SeetaFace\lib\libSeeta*

SOURCES += \
    clientwindow.cpp \
    main.cpp

HEADERS += \
    clientwindow.h

FORMS += \
    clientwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    icon.qrc
