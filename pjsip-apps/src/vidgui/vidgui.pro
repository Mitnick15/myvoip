win32 {
  DEFINES += PJ_WIN32=1
  INCLUDEPATH += ../../../pjlib/include ../../../pjlib-util/include \
		 ../../../pjnath/include ../../../pjmedia/include \
		 ../../../pjsip/include D:/sdl2/include

  # These to enable static linking
  #CONFIG += static
  #DEFINES += STATIC

  LIBS += ../../../lib/libpjproject-i386-Win32-vc14-Release.lib
  LIBS += -LD:/sdl2/lib/x86 -lSDL2 strmiids.lib Iphlpapi.lib dsound.lib \
  	  dxguid.lib netapi32.lib mswsock.lib ws2_32.lib odbc32.lib \
  	  odbccp32.lib ole32.lib user32.lib gdi32.lib advapi32.lib oleaut32.lib
} else {
  LIBS += $$system(make -f pj-pkgconfig.mak ldflags)
  QMAKE_CXXFLAGS += $$system(make --silent -f pj-pkgconfig.mak cflags)

  macx {
    QMAKE_CXXFLAGS += -ObjC++
  }
}

TEMPLATE = app
CONFIG += thread release
TARGET = vidgui
DEPENDPATH += .
QT += core widgets

# Input
HEADERS += vidgui.h vidwin.h
SOURCES += vidgui.cpp vidwin.cpp 