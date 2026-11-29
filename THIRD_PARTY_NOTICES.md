# Third-party notices

Bundled third-party components are governed by their respective licenses.

## FFTW 3.3.5 for Windows x64

The [MPAR archive](MPAR/3rd/fftw-3.3.5-dll64.zip) and
[SAR archive](SAR/3rd/fftw-3.3.5-dll64.zip) are identical. They contain the
official FFTW 3.3.5 Windows files and six additional Visual C++ `.lib` and
`.exp` files. The original `COPYING` and `COPYRIGHT` files are included
in both archives. The FFTW files are licensed under GPL-2.0-or-later.
[FFTW Windows distribution](https://www.fftw.org/install/windows.html)

The [FFTW 3.3.5 source archive](third-party/fftw-3.3.5/fftw-3.3.5.tar.gz)
and the [upstream Win64 build script](third-party/fftw-3.3.5/BUILD-MINGW64.sh)
provide corresponding source and build instructions for both copies. The
[Visual C++ import-library instructions](MPAR/3rd/fftw-3.3.5-dll64-lib的生成方式.txt)
document the steps for generating the additional files from the included
FFTW definition files.

## Java Taskflow Core

The bundled [Taskflow Core JAR](LaViCServiceRemix/libs/taskflow-core-1.0.0-SNAPSHOT.jar)
is `org.taskflow:taskflow-core:1.0.0-SNAPSHOT`. The upstream Maven project
file and the source paths for its 26 top-level classes match this binary.
The [upstream Apache-2.0 license](third-party/taskflow-core/LICENSE) accompanies
the JAR. [Taskflow Core source reference](https://github.com/ytyht226/taskflow/tree/17874525bced9c27e451eee86301ff8a8950fb00/taskflow-core)

The bundled JAR's SHA-256 is
`9f42641beb20a26fa663eabdcbc893508782bce4769011360e60d342b1a82db4`.

## Other retained notices

- DynEditor styles include their [MIT license notice](GaeactorEngineDynaModex/DynEditor/styles/LICENSE).
- Ratas includes its [MIT license notice](GaeactorEngineDynaModex/dyniel/instagent/ratas-master/LICENSE).
