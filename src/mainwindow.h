#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QSlider>
#include <QSpinBox>
#include <QLabel>
#include <QCheckBox>
#include <opencv2/videoio.hpp>
#include "imageprocessor.h"

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // 按钮槽
    void on_btnOpenCamera_clicked();
    void on_btnCloseCamera_clicked();
    void on_btnOpenImage_clicked();
    void on_btnSaveResult_clicked();
    void on_btnReset_clicked();

    // 参数调整槽
    void on_hMinSlider_valueChanged(int value);
    void on_hMaxSlider_valueChanged(int value);
    void on_sMinSlider_valueChanged(int value);
    void on_sMaxSlider_valueChanged(int value);
    void on_vMinSlider_valueChanged(int value);
    void on_vMaxSlider_valueChanged(int value);
    void on_minAreaSpinBox_valueChanged(int value);
    void on_maxAreaSpinBox_valueChanged(int value);

    // 定时器
    void on_captureTimer_timeout();
    void on_displayTimer_timeout();

private:
    void setupUI();
    void updateDisplay();
    void loadImage(const QString& filePath);
    void syncUIWithRange();

    Ui::MainWindow *ui;
    
    // 图像处理
    ImageProcessor m_processor;
    cv::Mat m_currentImage;
    cv::Mat m_originalImage;
    cv::Mat m_maskImage;
    cv::Mat m_resultImage;

    // 摄像头
    cv::VideoCapture m_camera;
    
    // 定时器
    QTimer m_captureTimer;
    QTimer m_displayTimer;

    // HSV参数
    ImageProcessor::HSVRange m_hsvRange;

    // 状态标志
    bool m_cameraRunning = false;
    bool m_imageLoaded = false;

    // UI指针
    QLabel *imgOriginal = nullptr;
    QLabel *imgMask = nullptr;
    QLabel *imgResult = nullptr;
    QLabel *statusLabel = nullptr;
    QLabel *infoLabel = nullptr;
    
    QPushButton *btnOpenCamera = nullptr;
    QPushButton *btnCloseCamera = nullptr;
    QPushButton *btnOpenImage = nullptr;
    QPushButton *btnSaveResult = nullptr;
    QPushButton *btnReset = nullptr;
    
    QSlider *hMinSlider = nullptr;
    QSlider *hMaxSlider = nullptr;
    QSlider *sMinSlider = nullptr;
    QSlider *sMaxSlider = nullptr;
    QSlider *vMinSlider = nullptr;
    QSlider *vMaxSlider = nullptr;
    
    QSpinBox *hMinSpin = nullptr;
    QSpinBox *hMaxSpin = nullptr;
    QSpinBox *sMinSpin = nullptr;
    QSpinBox *sMaxSpin = nullptr;
    QSpinBox *vMinSpin = nullptr;
    QSpinBox *vMaxSpin = nullptr;
    QSpinBox *minAreaSpinBox = nullptr;
    QSpinBox *maxAreaSpinBox = nullptr;
};

#endif // MAINWINDOW_H
