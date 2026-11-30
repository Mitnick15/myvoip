TEMPLATE = app
CONFIG += thread release c++11
CONFIG -= debug debug_and_release debug_and_release_target
TARGET = MyVoip
DESTDIR = $$quote($$OUT_PWD/release)

QT += core gui widgets network

!win32-msvc: error("MyVoip requires a Windows MSVC Qt kit.")
!equals(QT_ARCH, i386): error("Select a 32-bit MSVC Qt kit for the Win32 Release libraries.")

PJ_ROOT = $$clean_path($$PWD/../../..)
isEmpty(MYVOIP_SDL2): MYVOIP_SDL2 = $$(MYVOIP_SDL2)
isEmpty(MYVOIP_PJ_LIB): MYVOIP_PJ_LIB = $$quote($$PJ_ROOT/lib/libpjproject-i386-Win32-vc14-Release.lib)
isEmpty(MYVOIP_OPENH264_LIB): MYVOIP_OPENH264_LIB = $$quote($$PJ_ROOT/third_party/openh264/openh264.lib)

!exists("$$PJ_ROOT/pjlib/include/pj/config_site.h"): error("Copy config_site_win32.h.sample to pjlib/include/pj/config_site.h first.")
!exists("$$MYVOIP_SDL2/lib/x86/SDL2.lib"): error("Set MYVOIP_SDL2 to the SDL2 Visual C++ development package directory.")
!exists("$$MYVOIP_PJ_LIB"): error("Build the Win32 Release libpjproject target or supply MYVOIP_PJ_LIB.")
!exists("$$MYVOIP_OPENH264_LIB"): error("Supply a Win32 OpenH264 import library using MYVOIP_OPENH264_LIB.")

DEFINES += PJ_WIN32=1 PJ_M_I386=1 _CRT_SECURE_NO_WARNINGS
INCLUDEPATH += "$$PJ_ROOT/pjlib/include" \
               "$$PJ_ROOT/pjlib-util/include" \
               "$$PJ_ROOT/pjnath/include" \
               "$$PJ_ROOT/pjmedia/include" \
               "$$PJ_ROOT/pjsip/include"
LIBS += "$$MYVOIP_PJ_LIB" "$$MYVOIP_OPENH264_LIB" "$$MYVOIP_SDL2/lib/x86/SDL2.lib" \
        strmiids.lib Iphlpapi.lib dsound.lib dxguid.lib netapi32.lib \
        mswsock.lib ws2_32.lib odbc32.lib odbccp32.lib ole32.lib \
        user32.lib gdi32.lib advapi32.lib oleaut32.lib winmm.lib
QMAKE_CXXFLAGS += /utf-8

HEADERS += \
    MainWindow.h \
    VoiPEngine.h \
    CallHistory.h \
    RingTone.h \
    VideoHost.h \
    IncomingCallDialog.h \
    NetworkStatusDialog.h

SOURCES += \
    main.cpp \
    MainWindow.cpp \
    VoiPEngine.cpp \
    CallHistory.cpp \
    RingTone.cpp \
    VideoHost.cpp \
    IncomingCallDialog.cpp \
    NetworkStatusDialog.cpp

RESOURCES += app.qrc
