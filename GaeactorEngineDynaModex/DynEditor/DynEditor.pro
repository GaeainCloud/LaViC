QT       += core gui websockets printsupport

TARGET = DynEditor
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += force_debug_info
CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    DialogDyniePicklTargetPosAtt.cpp \
    DialogDynielSelectModelPosAttVariables.cpp \
    DialogLoadMonitorVars.cpp \
    DialogSelectModelVariableToSet.cpp \
    DynielCoreContainer.cpp \
    DynielEditorUtilities.cpp \
    FormTreeViewDataPort.cpp \
    QJsonModel.cpp \
    main.cpp \
    MainWindowDynEditor.cpp \
    qcustomplot.cpp

HEADERS += \
    DialogDyniePicklTargetPosAtt.h \
    DialogDynielSelectModelPosAttVariables.h \
    DialogLoadMonitorVars.h \
    DialogSelectModelVariableToSet.h \
    DynEditorGlobals.h \
    DynielCoreContainer.h \
    DynielEditorUtilities.h \
    FormTreeViewDataPort.h \
    MainWindowDynEditor.h \
    QJsonModel.h \
    qcustomplot.h \
    redirector.h

FORMS += \
    DialogDyniePicklTargetPosAtt.ui \
    DialogDynielSelectModelPosAttVariables.ui \
    DialogLoadMonitorVars.ui \
    DialogSelectModelVariableToSet.ui \
    FormTreeViewDataPort.ui \
    MainWindowDynEditor.ui

TRANSLATIONS += \
    DynEditor_zh_CN.ts
CONFIG += lrelease
CONFIG += embed_translations


include($$_PRO_FILE_PWD_/../projects/dyniel-gui-app-install.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-dynielcore.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-dynielmssn.pri)
include($$_PRO_FILE_PWD_/../projects/sdk-matlab.pri)


RESOURCES += \
    ../gui_resources/resources/common_style/style.qrc \
    resources.qrc


copyApp(DynEditor)
