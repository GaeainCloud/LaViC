TEMPLATE = subdirs

win32 {
SUBDIRS = Deconflictor \
        Deconflictor-gui
}

unix {
SUBDIRS = Deconflictor 
}
