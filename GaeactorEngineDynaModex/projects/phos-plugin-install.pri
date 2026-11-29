
# 设定了目标路径，生成的插件文件自动会进入这些路径下，不必再追加INSTALLS
#CONFIG(release, debug|release): DESTDIR = $$PWD/../installer/data/plugins
#CONFIG(debug, debug|release): DESTDIR = $$PWD/../src/phos-plugins/plugins/debug

defineTest(copyPlugin) {

win32:{
        CONFIG(debug, debug|release): {
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/*.json)
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/../../lib_x64/win/Debug/phos-plugins/$$1/debug/*.pdb)
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/../../lib_x64/win/Debug/phos-plugins/$$1/debug/*.dll)

            EXTRA_BINFILES_WIN = $${EXTRA_BINFILES}
            EXTRA_BINFILES_WIN ~= s,/,\\,g

            DESTDIR_WIN = $$_PRO_FILE_PWD_/../../../../bin/win64/debug/installer/data/plugins
            DESTDIR_WIN ~= s,/,\\,g

            QMAKE_POST_LINK += $$quote(if not exist $${DESTDIR_WIN} mkdir $${DESTDIR_WIN} $$escape_expand(\n\t))

            for(FILE,EXTRA_BINFILES_WIN){
                QMAKE_POST_LINK += $$quote(cmd /c copy /y $${FILE} $${DESTDIR_WIN}$$escape_expand(\n\t))
            }

            export(QMAKE_POST_LINK)
        }

        CONFIG(release, debug|release): {
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/*.json)
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/../../lib_x64/win/Release/phos-plugins/$$1/release/*.dll)

            EXTRA_BINFILES_WIN = $${EXTRA_BINFILES}
            EXTRA_BINFILES_WIN ~= s,/,\\,g

            DESTDIR_WIN = $$_PRO_FILE_PWD_/../../../../bin/win64/release/installer/data/plugins
            DESTDIR_WIN ~= s,/,\\,g

            QMAKE_POST_LINK += $$quote(if not exist $${DESTDIR_WIN} mkdir $${DESTDIR_WIN} $$escape_expand(\n\t))

            for(FILE,EXTRA_BINFILES_WIN){
                QMAKE_POST_LINK += $$quote(cmd /c copy /y $${FILE} $${DESTDIR_WIN}$$escape_expand(\n\t))
            }

            ###### copy pdb files
            EXTRA_PDBBINFILES += $$quote($$_PRO_FILE_PWD_/../../lib_x64/win/Release/phos-plugins/$$1/release/*.pdb)

            EXTRA_PDBBINFILES_WIN = $${EXTRA_PDBBINFILES}
            EXTRA_PDBBINFILES_WIN ~= s,/,\\,g

            DESTDIR_PDB_WIN = $$_PRO_FILE_PWD_/../../../../bin/win64/release-pdb/phos-plugins
            DESTDIR_PDB_WIN ~= s,/,\\,g

            QMAKE_POST_LINK += $$quote(if not exist $${DESTDIR_PDB_WIN} mkdir $${DESTDIR_PDB_WIN} $$escape_expand(\n\t))

            for(FILE,EXTRA_PDBBINFILES_WIN){
                QMAKE_POST_LINK += $$quote(cmd /c copy /y $${FILE} $${DESTDIR_PDB_WIN}$$escape_expand(\n\t))
            }

            export(QMAKE_POST_LINK)
        }
    }

    unix:{
        CONFIG(debug, debug|release): {
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/*.json)
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/../../lib_x64/lnx/Debug/phos-plugins/$${TARGET}/*.so*)

            EXTRA_BINFILES_LNX = $${EXTRA_BINFILES}

            EDESTDIR_LNX = $$_PRO_FILE_PWD_/../../../../bin/lnx/debug/installer/data/plugins

            QMAKE_POST_LINK += $$quote(mkdir -p $${EDESTDIR_LNX} $$escape_expand(\n\t))

            for(FILE,EXTRA_BINFILES_LNX){
                QMAKE_POST_LINK += $$quote(cp $${FILE} $${EDESTDIR_LNX}$$escape_expand(\n\t))
            }

            export(QMAKE_POST_LINK)
        }

        CONFIG(release, debug|release): {
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/*.json)
            EXTRA_BINFILES += $$quote($$_PRO_FILE_PWD_/../../lib_x64/lnx/Release/phos-plugins/$${TARGET}/*.so*)

            EXTRA_BINFILES_LNX = $${EXTRA_BINFILES}

            EDESTDIR_LNX = $$_PRO_FILE_PWD_/../../../../bin/lnx/release/installer/data/plugins

            QMAKE_POST_LINK += $$quote(mkdir -p $${EDESTDIR_LNX} $$escape_expand(\n\t))

            for(FILE,EXTRA_BINFILES_LNX){
                QMAKE_POST_LINK += $$quote(cp $${FILE} $${EDESTDIR_LNX}$$escape_expand(\n\t))
            }

            export(QMAKE_POST_LINK)
        }
    }
}
