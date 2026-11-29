TEMPLATE = subdirs
#CONFIG += ordered
win32 {
SUBDIRS += \
    MPAR-Service \
    MPAR-Workbench \
    mparcore \
    test-mpar1

MPAR-Service.depends = mparcore
MPAR-Workbench.depends = mparcore
test-mpar1.depends = mparcore
}

unix {
SUBDIRS += \
    MPAR-Service \
    MPAR-Workbench \
    mparcore

MPAR-Service.depends = mparcore
MPAR-Workbench.depends = mparcore
}

