# NOTES.txt
# CHANGES
# README
# help.html
# confrontapdf.1



QT += core gui widgets printsupport
DEFINES += POPPLER_QT6
CONFIG += c++17 gui
CONFIG += console
TEMPLATE = app
QMAKE_CXXFLAGS += /arch:AVX2
include(confrontapdf.pri)
# Poppler の include パス
# --- Poppler include ---
#INCLUDEPATH += C:/dev/poppler-build/_install/poppler/include
#INCLUDEPATH += C:/dev/poppler-build/_install/poppler/include/poppler
#INCLUDEPATH += C:/dev/poppler-build/_install/poppler/include/poppler/qt6
INCLUDEPATH += $$PWD/poppler/include
INCLUDEPATH += $$PWD/poppler/include/poppler
INCLUDEPATH += $$PWD/poppler/include/poppler/qt6

# --- Poppler libs ---
#LIBS += -LC:/dev/poppler-build/_install/poppler/lib
LIBS += -L$$PWD/poppler/lib
LIBS += -lpoppler
LIBS += -lpoppler-qt6


# --- Tesseract / Leptonica の include ---
#INCLUDEPATH += C:/dev/vcpkg/installed/x64-windows/include

# --- Tesseract / Leptonica の lib ---
#LIBS += -LC:/dev/poppler-build/_install/tesseract/lib
#LIBS += -LC:/dev/poppler-build/_install/leptonica/lib
#LIBS += -ltesseract53
#LIBS += -lleptonica-1.87.0



# ビルドディレクトリ
DESTDIR = build
OBJECTS_DIR = build/obj
MOC_DIR = build/moc
UI_DIR = build/ui
RCC_DIR = build/rcc

