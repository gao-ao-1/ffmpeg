QT       += core gui multimedia

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
msvc{
    QMAKE_CXXFLAGS += /utf-8
}
CONFIG += c++11
CONFIG += c++17
# The following define makes your compiler emit warnings if you use
# any Qt feature that has been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


# FFmpeg通用配置（复制到任意Qt项目的.pro即可）
FFMPEG_DIR = E:/ffmpeg/ffmpeg-master-latest-win64-gpl-shared  # 改成你的固定路径

# 头文件路径
INCLUDEPATH += $$FFMPEG_DIR/include

# 库链接
LIBS += -L$$FFMPEG_DIR/lib \
        -lavcodec \
        -lavformat \
        -lavutil \
        -lswscale \
        -lswresample \
        -lavfilter

# 自动复制DLL到运行目录（Windows）
win32 {
    DST_DIR = $$OUT_PWD/release
    exists($$DST_DIR) {
        COPY_FILES += $$FFMPEG_DIR/bin/*.dll $$DST_DIR/
    }
    DST_DIR_D = $$OUT_PWD/debug
    exists($$DST_DIR_D) {
        COPY_FILES += $$FFMPEG_DIR/bin/*.dll $$DST_DIR_D/
    }
}

SOURCES += \
    main.cpp \
    mainwindow.cpp

HEADERS += \
    mainwindow.h

FORMS += \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
