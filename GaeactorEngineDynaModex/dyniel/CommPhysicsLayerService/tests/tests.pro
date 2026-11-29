TEMPLATE = app
TARGET = test_comm_physics
CONFIG += console c++17 testcase
QT += core testlib

# Source and include paths
INCLUDEPATH += .. \
               ../../../../bin/win64/sdk/src/dyniel/gaeactor-utils \
               ../../../../bin/win64/sdk/src/dyniel/gaeacomm \
               ../../../../bin/win64/sdk/src/dyniel/propagator \
               ../../../../bin/win64/sdk/src/dyniel/gaingraph \
               ../../../../bin/win64/sdk/src/dyniel/freqdist \
               ../../../../bin/win64/sdk/src/dyniel/commcluster \
               ../../../../bin/win64/sdk/src/dyniel/radionoise \
               ../../../../bin/win64/sdk/src/dyniel/instagent

# Include necessary project settings
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-propagator.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaingraph.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-freqdist.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-radionoise.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-geos.pri)

# Test sources
SOURCES += test_comm_physics_manager.cpp \
           ../CommPhysicalLayerServiceManager.cpp

HEADERS += ../CommPhysicalLayerServiceManager.h

DEFINES += BUILD_WITH_EASY_PROFILER
