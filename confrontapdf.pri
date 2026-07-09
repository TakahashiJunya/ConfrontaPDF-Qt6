# part of ConfrontaPDF project

HEADERS	     += mainwindow.hpp \
    compare_engine.h \
    comparemode.h \
    comparepageresult.hpp \
    differencetype.h \
    drawmode.h \
    pdfdocument.h \
    pdfpage.h \
    pdftextbox.h \
    pure_diff.h \
    pure_diff_text.h \
    showmode.h \
    viewrenderer.h \
    startupparameters.h \
    utils.h \
    status.h \
    compareresults.h \
    docinfo.h \
    batchcompare.h \
    commandlinemanager.h
SOURCES      += mainwindow.cpp \
    compare_engine.cpp \
    pdfdocument.cpp \
    pdfpage.cpp \
    pure_diff.cpp \
    pure_diff_text.cpp \
    viewrenderer.cpp \
    startupparameters.cpp \
    utils.cpp \
    status.cpp \
    compareresults.cpp \
    docinfo.cpp \
    batchcompare.cpp \
    commandlinemanager.cpp
HEADERS	     += textitem.hpp
SOURCES	     += textitem.cpp
HEADERS	     += aboutform.hpp
SOURCES      += aboutform.cpp
HEADERS	     += optionsform.hpp
SOURCES      += optionsform.cpp
HEADERS	     += helpform.hpp
SOURCES      += helpform.cpp
HEADERS	     += saveform.hpp
SOURCES      += saveform.cpp
HEADERS	     += generic.hpp
SOURCES	     += generic.cpp
HEADERS	     += sequence_matcher.hpp
SOURCES      += sequence_matcher.cpp
SOURCES      += main.cpp
HEADERS	     += lineedit.hpp
SOURCES	     += lineedit.cpp
HEADERS	     += label.hpp
SOURCES	     += label.cpp
RESOURCES    += resources.qrc
TRANSLATIONS += confrontapdf_cz.ts
TRANSLATIONS += confrontapdf_fr.ts
TRANSLATIONS += confrontapdf_de.ts
TRANSLATIONS += confrontapdf_es.ts
CODECFORTR    = UTF-8
DEFINES += USE_QT6

win32:RC_FILE = win.rc


