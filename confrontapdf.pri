# part of ConfrontaPDF project

INCLUDEPATH += $$PWD/src

HEADERS += \
    src/mainwindow.hpp \
    src/compare_engine.h \
    src/comparemode.h \
    src/comparepageresult.hpp \
    src/differencetype.h \
    src/drawmode.h \
    src/pdfdocument.h \
    src/pdfpage.h \
    src/pdftextbox.h \
    src/pure_diff.h \
    src/pure_diff_text.h \
    src/showmode.h \
    src/viewrenderer.h \
    src/startupparameters.h \
    src/utils.h \
    src/status.h \
    src/compareresults.h \
    src/docinfo.h \
    src/batchcompare.h \
    src/commandlinemanager.h \
    src/textitem.hpp \
    src/aboutform.hpp \
    src/optionsform.hpp \
    src/helpform.hpp \
    src/saveform.hpp \
    src/generic.hpp \
    src/sequence_matcher.hpp \
    src/lineedit.hpp \
    src/label.hpp

SOURCES += \
    src/mainwindow.cpp \
    src/compare_engine.cpp \
    src/pdfdocument.cpp \
    src/pdfpage.cpp \
    src/pure_diff.cpp \
    src/pure_diff_text.cpp \
    src/viewrenderer.cpp \
    src/startupparameters.cpp \
    src/utils.cpp \
    src/status.cpp \
    src/compareresults.cpp \
    src/docinfo.cpp \
    src/batchcompare.cpp \
    src/commandlinemanager.cpp \
    src/textitem.cpp \
    src/aboutform.cpp \
    src/optionsform.cpp \
    src/helpform.cpp \
    src/saveform.cpp \
    src/generic.cpp \
    src/sequence_matcher.cpp \
    src/lineedit.cpp \
    src/label.cpp \
    src/main.cpp

RESOURCES += resources.qrc

TRANSLATIONS += \
    confrontapdf_cz.ts \
    confrontapdf_fr.ts \
    confrontapdf_de.ts \
    confrontapdf_es.ts

CODECFORTR = UTF-8
DEFINES += USE_QT6

win32:RC_FILE = win.rc
