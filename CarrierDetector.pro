QT += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = CarrierDetector
TEMPLATE = app

CONFIG += c++11

SOURCES += \
    src/main.cpp \
    src/mainwindow.cpp \
    src/imageprocessor.cpp

HEADERS += \
    src/mainwindow.h \
    src/imageprocessor.h

FORMS += \
    src/mainwindow.ui

# OpenCV Configuration
# 修改这里为你的OpenCV安装路径
OPENCV_PATH = C:/opencv

INCLUDEPATH += $${OPENCV_PATH}/include

# 根据你的OpenCV版本调整库名
LIBS += -L$${OPENCV_PATH}/lib \
    -lopencv_core4 \
    -lopencv_imgproc4 \
    -lopencv_highgui4 \
    -lopencv_videoio4
