QT       += core gui xml widgets

CONFIG += c++17
# Qt Location/Positioning modules (Qt Location & Qt Positioning)
#QT += location positioning
# Qt SVG module (Qt6 uses 'svg')
QT += svg

#QT += core gui widgets webenginewidgets


# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    Simulation.cpp \
    Vehicule.cpp \
    arete.cpp \
    graphe.cpp \
    main.cpp \
    mainwindow.cpp \
    noeud.cpp

HEADERS += \
    Simulation.h \
    Vehicule.h \
    arete.h \
    graphe.h \
    mainwindow.h \
    noeud.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES +=

RESOURCES += \
    resources.qrc
