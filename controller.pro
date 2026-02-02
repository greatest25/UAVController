QT       += core gui vsoa

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    Core/customwindow.cpp \
    ui/dashboard/customdashboard.cpp \
    ui/widgets/compasswidget.cpp \
    ui/widgets/dronestatuswidget.cpp \
    ui/widgets/joystickwidget.cpp \
    ui/widgets/minimapwidget.cpp \
    ui/widgets/radarwidget.cpp \

HEADERS += \
    Core/customwindow.h \
    Core/obstacle_types.h \
    ui/dashboard/customdashboard.h \
    ui/widgets/compasswidget.h \
    ui/widgets/dronestatuswidget.h \
    ui/widgets/joystickwidget.h \
    ui/widgets/minimapwidget.h \
    ui/widgets/radarwidget.h \

# FORMS += \
#     mainwindow.ui
# 注释掉UI文件，现在使用完全自定义绘制的UI

# To use Qwt in your project, enable the USE_QWT=1.
#USE_QWT = 1
!isEmpty(USE_QWT) {
    LIBS += -L$$[QT_INSTALL_PREFIX]\lib -lqwt
    INCLUDEPATH += $$[QT_INSTALL_PREFIX]\include\Qwt
}

# Default rules for deployment.
sylixos: target.path = /apps/$${TARGET}
else: qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

SUBDIRS += \
    controller.pro

DISTFILES += \
    docs/操作说明文档.md
