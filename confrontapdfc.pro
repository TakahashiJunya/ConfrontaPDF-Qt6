# NOTES.txt
# CHANGES
# README
# help.html
# confrontapdfc.1
#DEFINES	     += DEBUG

DEFINES	     += COMPARA_IS_CONSOLE

include(confrontapdf.pri)

DESTDIR = build
OBJECTS_DIR = build/c/obj
MOC_DIR = build/c/moc
UI_DIR = build/c/ui
UI_HEADERS_DIR = buildui/c/include
UI_SOURCES_DIR = buildui/c/src
RCC_DIR = build/c/rcc

QMAKE_CXXFLAGS_RELEASE += /MD
QMAKE_CFLAGS_RELEASE += /MD
QMAKE_CXXFLAGS_DEBUG += /MDd
QMAKE_CFLAGS_DEBUG += /MDd

QT -= gui widgets printsupport
QT += core
CONFIG   += console c++17
# this is questionable for command line app on macos
CONFIG   -= app_bundle


# Poppler の include パス-
INCLUDEPATH += C:/dev/poppler-build/_install/poppler/include
INCLUDEPATH += C:/dev/poppler-build/_install/poppler/include/poppler
INCLUDEPATH += C:/dev/poppler-build/_install/poppler/include/poppler/qt6

# --- Poppler libs ---
LIBS += -LC:/dev/poppler-build/_install/poppler/lib
LIBS += -lpoppler
LIBS += -lpoppler-qt6

# --- Tesseract / Leptonica の include ---
INCLUDEPATH += C:/dev/vcpkg/installed/x64-windows/include

# --- Tesseract / Leptonica の lib ---
LIBS += -LC:/dev/poppler-build/_install/tesseract/lib
LIBS += -LC:/dev/poppler-build/_install/leptonica/lib
LIBS += -ltesseract53
LIBS += -lleptonica-1.87.0

