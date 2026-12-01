TEMPLATE = app
CONFIG += console c++17
CONFIG -= app_bundle
CONFIG -= qt
TARGET = s2_spruceDieback4force
#QMAKE_LFLAGS+=-fopenmp
#QMAKE_CXXFLAGS+=-fopenmp

LIBS = -lboost_program_options -ltbb -fopenmp -lboost_filesystem -ljansson

LIBS += -L$$PWD/usr/include/ -lsqlite3
LIBS += -L$$PWD/usr/include/gdal/ -lgdal

INCLUDEPATH += /usr/include/gdal/
DEPENDPATH += /usr/include/gdal/

INCLUDEPATH += $$PWD../third-party/libzipp/src/
DEPENDPATH += $$PWD../third-party/libzipp/src/
INCLUDEPATH += $$PWD../third-party/rapidxml/
DEPENDPATH += $$PWD../third-party/rapidxml/

INCLUDEPATH += /usr/include/date/include/date
DEPENDPATH += /usr/include/date/include/date
INCLUDEPATH += /usr/include/rapidjson/
DEPENDPATH += /usr/include/rapidjson/

INCLUDEPATH += ../../force/src/modules/higher-level/
DEPENDPATH += ../../force/src/modules/higher-level/
INCLUDEPATH += ../../force/src/modules/cross-level/
DEPENDPATH += ../../force/src/modules/cross-level/

HEADERS += \
    ../third-party/rapidxml/rapidxml.hpp \
    ../third-party/rapidxml/rapidxml_iterators.hpp \
    ../source/rasterfile.h \
    ../source/ts1pos.h \
    ../third-party/date/include/date/date.h\
    ../source/tuiles2OneDate.h \
    ../source/tuiles2onedatesco.h\
    dc_barkbeetle.h\
    ../../force/src/modules/cross-level/alloc-cl.h\
    ../../force/src/modules/cross-level/cite-cl.h\
    ../../force/src/modules/cross-level/const-cl.h\
    ../../force/src/modules/cross-level/cube-cl.h\
    ../../force/src/modules/cross-level/date-cl.h\
    ../../force/src/modules/cross-level/datesys-cl.h\
    ../../force/src/modules/cross-level/dir-cl.h\
    ../../force/src/modules/cross-level/enum-cl.h\
    ../../force/src/modules/cross-level/gdalopt-cl.h\
    ../../force/src/modules/cross-level/konami-cl.h\
    ../../force/src/modules/cross-level/lock-cl.h\
    ../../force/src/modules/cross-level/param-cl.h\
    ../../force/src/modules/cross-level/quality-cl.h\
    ../../force/src/modules/cross-level/queue-cl.h\
    ../../force/src/modules/cross-level/read-cl.h\
    ../../force/src/modules/cross-level/string-cl.h\
    ../../force/src/modules/cross-level/sun-cl.h\
    ../../force/src/modules/cross-level/sys-cl.h\
    ../../force/src/modules/cross-level/tile-cl.h\
    ../../force/src/modules/cross-level/utils-cl.h\
    ../../force/src/modules/higher-level/param-hl.h \
    ../../force/src/modules/higher-level/sensor-hl.h \
    ../../force/src/modules/higher-level/index-parse-hl.h \
    ../../force/src/modules/cross-level/json-cl.h \
    ../../force/src/modules/higher-level/read-ard-hl.h \
    ../../force/src/modules/cross-level/brick_base-cl.h \
    ../../force/src/modules/cross-level/cube-cl.h\
    ../../force/src/modules/cross-level/imagefuns-cl.h\
    ../../force/src/modules/cross-level/quality-cl.h\
    ../../force/src/modules/cross-level/warp-cl.h \


SOURCES += main.cpp \
    ../source/rasterfile.cpp \
    ../source/ts1pos.cpp \
    ../source/tuiles2OneDate.cpp \
    ../source/tuiles2onedatesco.cpp \
    dc_barkbeetle.cpp \
    ../../force/src/modules/higher-level/param-hl.c \

SOURCES += ../../force/src/modules/cross-level/alloc-cl.c\
../../force/src/modules/cross-level/cite-cl.c\
../../force/src/modules/cross-level/cube-cl.c\
../../force/src/modules/cross-level/date-cl.c\
../../force/src/modules/cross-level/datesys-cl.c\
../../force/src/modules/cross-level/dir-cl.c\
../../force/src/modules/cross-level/enum-cl.c\
../../force/src/modules/cross-level/gdalopt-cl.c\
../../force/src/modules/cross-level/konami-cl.c\
../../force/src/modules/cross-level/lock-cl.c\
../../force/src/modules/cross-level/param-cl.c\
../../force/src/modules/cross-level/quality-cl.c\
../../force/src/modules/cross-level/queue-cl.c\
../../force/src/modules/cross-level/read-cl.c\
../../force/src/modules/cross-level/string-cl.c\
../../force/src/modules/cross-level/sun-cl.c\
../../force/src/modules/cross-level/sys-cl.c\
../../force/src/modules/cross-level/tile-cl.c\
../../force/src/modules/cross-level/utils-cl.c\
../../force/src/modules/higher-level/index-parse-hl.c \
../../force/src/modules/higher-level/sensor-hl.c \
../../force/src/modules/cross-level/json-cl.c \
../../force/src/modules/higher-level/read-ard-hl.c \
../../force/src/modules/cross-level/brick_base-cl.c \
../../force/src/modules/cross-level/cube-cl.c\
../../force/src/modules/cross-level/imagefuns-cl.c\
../../force/src/modules/cross-level/quality-cl.c\
../../force/src/modules/cross-level/warp-cl.c \
