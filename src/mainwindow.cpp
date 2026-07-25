#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QFileDialog>
#include <QMessageBox>
#include <QGroupBox>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/highgui.hpp>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Carrier Detector - 物体提取工具");
    setGeometry(100, 100, 1400, 900);

    // 设置默认HSV范围（白色）
    m_hsvRange.hMin = 0;
    m_hsvRange.hMax = 180;
    m_hsvRange.sMin = 0;
    m_hsvRange.sMax = 30;
    m_hsvRange.vMin = 200;
    m_hsvRange.vMax = 255;
    m_hsvRange.minArea = 500;
    m_hsvRange.maxArea = 500000;

    setupUI();

    // 连接定时器
    connect(&m_captureTimer, &QTimer::timeout, this, &MainWindow::on_captureTimer_timeout);
    connect(&m_displayTimer, &QTimer::timeout, this, &MainWindow::on_displayTimer_timeout);

    // 显示定时器定时更新UI
    m_displayTimer.start(50);
}

MainWindow::~MainWindow()
{
    if (m_cameraRunning) {
        m_captureTimer.stop();
        m_camera.release();
    }
}

void MainWindow::setupUI()
{
    // 创建中央widget
    QWidget *centralWidget = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);

    // ===== 左侧：图像显示区域 =====
    QVBoxLayout *imageLayout = new QVBoxLayout();

    // 原图
    QLabel *labelOriginal = new QLabel("原始图像");
    imgOriginal = new QLabel();
    imgOriginal->setMinimumSize(300, 300);
    imgOriginal->setStyleSheet("border: 1px solid gray; background-color: #f0f0f0;");
    imgOriginal->setAlignment(Qt::AlignCenter);
    imgOriginal->setScaledContents(true);

    // 掩码
    QLabel *labelMask = new QLabel("检测掩码");
    imgMask = new QLabel();
    imgMask->setMinimumSize(300, 300);
    imgMask->setStyleSheet("border: 1px solid gray; background-color: #f0f0f0;");
    imgMask->setAlignment(Qt::AlignCenter);
    imgMask->setScaledContents(true);

    // 结果
    QLabel *labelResult = new QLabel("提取结果");
    imgResult = new QLabel();
    imgResult->setMinimumSize(300, 300);
    imgResult->setStyleSheet("border: 1px solid gray; background-color: #f0f0f0;");
    imgResult->setAlignment(Qt::AlignCenter);
    imgResult->setScaledContents(true);

    // 布局图像
    QHBoxLayout *imgRowLayout = new QHBoxLayout();
    
    QVBoxLayout *col1 = new QVBoxLayout();
    col1->addWidget(labelOriginal);
    col1->addWidget(imgOriginal, 1);
    imgRowLayout->addLayout(col1);
    
    QVBoxLayout *col2 = new QVBoxLayout();
    col2->addWidget(labelMask);
    col2->addWidget(imgMask, 1);
    imgRowLayout->addLayout(col2);
    
    QVBoxLayout *col3 = new QVBoxLayout();
    col3->addWidget(labelResult);
    col3->addWidget(imgResult, 1);
    imgRowLayout->addLayout(col3);

    imageLayout->addLayout(imgRowLayout, 1);

    // 状态信息
    statusLabel = new QLabel();
    statusLabel->setText("就绪");
    statusLabel->setStyleSheet("padding: 5px; background-color: #e8f5e9; border-radius: 3px;");
    imageLayout->addWidget(statusLabel);

    mainLayout->addLayout(imageLayout, 2);

    // ===== 右侧：控制面板 =====
    QVBoxLayout *controlLayout = new QVBoxLayout();

    // 按钮组
    QGroupBox *btnGroup = new QGroupBox("控制");
    QVBoxLayout *btnLayout = new QVBoxLayout();

    btnOpenCamera = new QPushButton("启动摄像头");
    connect(btnOpenCamera, &QPushButton::clicked, this, &MainWindow::on_btnOpenCamera_clicked);

    btnCloseCamera = new QPushButton("关闭摄像头");
    btnCloseCamera->setEnabled(false);
    connect(btnCloseCamera, &QPushButton::clicked, this, &MainWindow::on_btnCloseCamera_clicked);

    btnOpenImage = new QPushButton("打开图片");
    connect(btnOpenImage, &QPushButton::clicked, this, &MainWindow::on_btnOpenImage_clicked);

    btnSaveResult = new QPushButton("保存结果");
    btnSaveResult->setEnabled(false);
    connect(btnSaveResult, &QPushButton::clicked, this, &MainWindow::on_btnSaveResult_clicked);

    btnReset = new QPushButton("重置参数");
    connect(btnReset, &QPushButton::clicked, this, &MainWindow::on_btnReset_clicked);

    btnLayout->addWidget(btnOpenCamera);
    btnLayout->addWidget(btnCloseCamera);
    btnLayout->addWidget(btnOpenImage);
    btnLayout->addWidget(btnSaveResult);
    btnLayout->addWidget(btnReset);
    btnGroup->setLayout(btnLayout);
    controlLayout->addWidget(btnGroup);

    // HSV参数调整
    QGroupBox *hsvGroup = new QGroupBox("HSV参数");
    QVBoxLayout *hsvLayout = new QVBoxLayout();

    // H范围
    QHBoxLayout *hLayout = new QHBoxLayout();
    hLayout->addWidget(new QLabel("H:"));
    hMinSlider = new QSlider(Qt::Horizontal);
    hMinSlider->setRange(0, 180);
    hMinSlider->setValue(0);
    connect(hMinSlider, QOverload<int>::of(&QSlider::valueChanged), this, &MainWindow::on_hMinSlider_valueChanged);
    hLayout->addWidget(hMinSlider);
    
    hMinSpin = new QSpinBox();
    hMinSpin->setRange(0, 180);
    hMinSpin->setValue(0);
    hLayout->addWidget(hMinSpin);
    
    hMaxSlider = new QSlider(Qt::Horizontal);
    hMaxSlider->setRange(0, 180);
    hMaxSlider->setValue(180);
    connect(hMaxSlider, QOverload<int>::of(&QSlider::valueChanged), this, &MainWindow::on_hMaxSlider_valueChanged);
    hLayout->addWidget(hMaxSlider);
    
    hMaxSpin = new QSpinBox();
    hMaxSpin->setRange(0, 180);
    hMaxSpin->setValue(180);
    hLayout->addWidget(hMaxSpin);
    hsvLayout->addLayout(hLayout);

    // S范围
    QHBoxLayout *sLayout = new QHBoxLayout();
    sLayout->addWidget(new QLabel("S:"));
    sMinSlider = new QSlider(Qt::Horizontal);
    sMinSlider->setRange(0, 255);
    sMinSlider->setValue(0);
    connect(sMinSlider, QOverload<int>::of(&QSlider::valueChanged), this, &MainWindow::on_sMinSlider_valueChanged);
    sLayout->addWidget(sMinSlider);
    
    sMinSpin = new QSpinBox();
    sMinSpin->setRange(0, 255);
    sMinSpin->setValue(0);
    sLayout->addWidget(sMinSpin);
    
    sMaxSlider = new QSlider(Qt::Horizontal);
    sMaxSlider->setRange(0, 255);
    sMaxSlider->setValue(30);
    connect(sMaxSlider, QOverload<int>::of(&QSlider::valueChanged), this, &MainWindow::on_sMaxSlider_valueChanged);
    sLayout->addWidget(sMaxSlider);
    
    sMaxSpin = new QSpinBox();
    sMaxSpin->setRange(0, 255);
    sMaxSpin->setValue(30);
    sLayout->addWidget(sMaxSpin);
    hsvLayout->addLayout(sLayout);

    // V范围
    QHBoxLayout *vLayout = new QHBoxLayout();
    vLayout->addWidget(new QLabel("V:"));
    vMinSlider = new QSlider(Qt::Horizontal);
    vMinSlider->setRange(0, 255);
    vMinSlider->setValue(200);
    connect(vMinSlider, QOverload<int>::of(&QSlider::valueChanged), this, &MainWindow::on_vMinSlider_valueChanged);
    vLayout->addWidget(vMinSlider);
    
    vMinSpin = new QSpinBox();
    vMinSpin->setRange(0, 255);
    vMinSpin->setValue(200);
    vLayout->addWidget(vMinSpin);
    
    vMaxSlider = new QSlider(Qt::Horizontal);
    vMaxSlider->setRange(0, 255);
    vMaxSlider->setValue(255);
    connect(vMaxSlider, QOverload<int>::of(&QSlider::valueChanged), this, &MainWindow::on_vMaxSlider_valueChanged);
    vLayout->addWidget(vMaxSlider);
    
    vMaxSpin = new QSpinBox();
    vMaxSpin->setRange(0, 255);
    vMaxSpin->setValue(255);
    vLayout->addWidget(vMaxSpin);
    hsvLayout->addLayout(vLayout);

    hsvGroup->setLayout(hsvLayout);
    controlLayout->addWidget(hsvGroup);

    // 面积参数
    QGroupBox *areaGroup = new QGroupBox("面积过滤");
    QVBoxLayout *areaLayout = new QVBoxLayout();

    QHBoxLayout *minAreaLayout = new QHBoxLayout();
    minAreaLayout->addWidget(new QLabel("最小:"));
    minAreaSpinBox = new QSpinBox();
    minAreaSpinBox->setRange(0, 1000000);
    minAreaSpinBox->setValue(500);
    minAreaSpinBox->setSingleStep(100);
    connect(minAreaSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::on_minAreaSpinBox_valueChanged);
    minAreaLayout->addWidget(minAreaSpinBox);
    areaLayout->addLayout(minAreaLayout);

    QHBoxLayout *maxAreaLayout = new QHBoxLayout();
    maxAreaLayout->addWidget(new QLabel("最大:"));
    maxAreaSpinBox = new QSpinBox();
    maxAreaSpinBox->setRange(0, 1000000);
    maxAreaSpinBox->setValue(500000);
    maxAreaSpinBox->setSingleStep(10000);
    connect(maxAreaSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, &MainWindow::on_maxAreaSpinBox_valueChanged);
    maxAreaLayout->addWidget(maxAreaSpinBox);
    areaLayout->addLayout(maxAreaLayout);

    areaGroup->setLayout(areaLayout);
    controlLayout->addWidget(areaGroup);

    // 信息面板
    QGroupBox *infoGroup = new QGroupBox("信息");
    QVBoxLayout *infoLayout = new QVBoxLayout();
    
    infoLabel = new QLabel();
    infoLabel->setText("轮廓数: 0\n最大轮廓面积: 0");
    infoLabel->setStyleSheet("font-family: 'Courier New'; font-size: 9pt;");
    
    infoLayout->addWidget(infoLabel);
    infoGroup->setLayout(infoLayout);
    controlLayout->addWidget(infoGroup);

    controlLayout->addStretch();
    mainLayout->addLayout(controlLayout, 1);

    setCentralWidget(centralWidget);
}

void MainWindow::on_btnOpenCamera_clicked()
{
    m_camera.open(0);
    if (!m_camera.isOpened()) {
        QMessageBox::warning(this, "错误", "无法打开摄像头");
        return;
    }
    m_camera.set(cv::CAP_PROP_FRAME_WIDTH, 640);
    m_camera.set(cv::CAP_PROP_FRAME_HEIGHT, 480);
    
    m_cameraRunning = true;
    m_imageLoaded = false;
    btnOpenCamera->setEnabled(false);
    btnCloseCamera->setEnabled(true);
    btnOpenImage->setEnabled(false);
    statusLabel->setText("摄像头运行中...");
    
    m_captureTimer.start(33);  // ~30fps
}

void MainWindow::on_btnCloseCamera_clicked()
{
    if (m_camera.isOpened()) {
        m_captureTimer.stop();
        m_camera.release();
    }
    m_cameraRunning = false;
    btnOpenCamera->setEnabled(true);
    btnCloseCamera->setEnabled(false);
    btnOpenImage->setEnabled(true);
    statusLabel->setText("摄像头已关闭");
}

void MainWindow::on_btnOpenImage_clicked()
{
    QString filePath = QFileDialog::getOpenFileName(this, 
        "选择图片", "", 
        "图片文件 (*.jpg *.jpeg *.png *.bmp);;所有文件 (*.*)");
    
    if (filePath.isEmpty())
        return;
    
    loadImage(filePath);
}

void MainWindow::loadImage(const QString& filePath)
{
    cv::Mat image = cv::imread(filePath.toStdString());
    if (image.empty()) {
        QMessageBox::warning(this, "错误", "无法打开图片");
        return;
    }
    
    if (m_cameraRunning) {
        on_btnCloseCamera_clicked();
    }
    
    m_originalImage = image.clone();
    m_currentImage = image.clone();
    m_imageLoaded = true;
    btnSaveResult->setEnabled(true);
    statusLabel->setText("已加载图片: " + filePath);
    
    updateDisplay();
}

void MainWindow::on_btnSaveResult_clicked()
{
    if (m_resultImage.empty()) {
        QMessageBox::warning(this, "警告", "没有可保存的结果");
        return;
    }
    
    QString filePath = QFileDialog::getSaveFileName(this,
        "保存结果", "",
        "PNG图片 (*.png);;JPG图片 (*.jpg);;所有文件 (*.*)");
    
    if (!filePath.isEmpty()) {
        cv::imwrite(filePath.toStdString(), m_resultImage);
        QMessageBox::information(this, "成功", "结果已保存");
    }
}

void MainWindow::on_btnReset_clicked()
{
    m_hsvRange.hMin = 0;
    m_hsvRange.hMax = 180;
    m_hsvRange.sMin = 0;
    m_hsvRange.sMax = 30;
    m_hsvRange.vMin = 200;
    m_hsvRange.vMax = 255;
    m_hsvRange.minArea = 500;
    m_hsvRange.maxArea = 500000;
    syncUIWithRange();
    statusLabel->setText("参数已重置");
}

void MainWindow::syncUIWithRange()
{
    hMinSlider->blockSignals(true);
    hMaxSlider->blockSignals(true);
    sMinSlider->blockSignals(true);
    sMaxSlider->blockSignals(true);
    vMinSlider->blockSignals(true);
    vMaxSlider->blockSignals(true);
    minAreaSpinBox->blockSignals(true);
    maxAreaSpinBox->blockSignals(true);

    hMinSlider->setValue(m_hsvRange.hMin);
    hMaxSlider->setValue(m_hsvRange.hMax);
    sMinSlider->setValue(m_hsvRange.sMin);
    sMaxSlider->setValue(m_hsvRange.sMax);
    vMinSlider->setValue(m_hsvRange.vMin);
    vMaxSlider->setValue(m_hsvRange.vMax);
    minAreaSpinBox->setValue(m_hsvRange.minArea);
    maxAreaSpinBox->setValue(m_hsvRange.maxArea);

    hMinSlider->blockSignals(false);
    hMaxSlider->blockSignals(false);
    sMinSlider->blockSignals(false);
    sMaxSlider->blockSignals(false);
    vMinSlider->blockSignals(false);
    vMaxSlider->blockSignals(false);
    minAreaSpinBox->blockSignals(false);
    maxAreaSpinBox->blockSignals(false);
}

void MainWindow::on_hMinSlider_valueChanged(int value)
{
    m_hsvRange.hMin = value;
    hMinSpin->blockSignals(true);
    hMinSpin->setValue(value);
    hMinSpin->blockSignals(false);
}

void MainWindow::on_hMaxSlider_valueChanged(int value)
{
    m_hsvRange.hMax = value;
    hMaxSpin->blockSignals(true);
    hMaxSpin->setValue(value);
    hMaxSpin->blockSignals(false);
}

void MainWindow::on_sMinSlider_valueChanged(int value)
{
    m_hsvRange.sMin = value;
    sMinSpin->blockSignals(true);
    sMinSpin->setValue(value);
    sMinSpin->blockSignals(false);
}

void MainWindow::on_sMaxSlider_valueChanged(int value)
{
    m_hsvRange.sMax = value;
    sMaxSpin->blockSignals(true);
    sMaxSpin->setValue(value);
    sMaxSpin->blockSignals(false);
}

void MainWindow::on_vMinSlider_valueChanged(int value)
{
    m_hsvRange.vMin = value;
    vMinSpin->blockSignals(true);
    vMinSpin->setValue(value);
    vMinSpin->blockSignals(false);
}

void MainWindow::on_vMaxSlider_valueChanged(int value)
{
    m_hsvRange.vMax = value;
    vMaxSpin->blockSignals(true);
    vMaxSpin->setValue(value);
    vMaxSpin->blockSignals(false);
}

void MainWindow::on_minAreaSpinBox_valueChanged(int value)
{
    m_hsvRange.minArea = value;
}

void MainWindow::on_maxAreaSpinBox_valueChanged(int value)
{
    m_hsvRange.maxArea = value;
}

void MainWindow::on_captureTimer_timeout()
{
    if (!m_camera.isOpened())
        return;
    
    m_camera >> m_currentImage;
    if (m_currentImage.empty())
        return;
    
    m_originalImage = m_currentImage.clone();
    m_imageLoaded = true;
}

void MainWindow::on_displayTimer_timeout()
{
    if (!m_imageLoaded || m_currentImage.empty())
        return;
    
    updateDisplay();
}

void MainWindow::updateDisplay()
{
    // 检测物体
    m_maskImage = m_processor.detectObject(m_currentImage, m_hsvRange);
    
    // 提取物体
    m_resultImage = m_processor.extractObject(m_currentImage, m_maskImage);
    
    // 显示图像
    QPixmap origPixmap = QPixmap::fromImage(
        ImageProcessor::cvMatToQImage(m_currentImage).scaledToWidth(300, Qt::SmoothTransformation));
    imgOriginal->setPixmap(origPixmap);
    
    QPixmap maskPixmap = QPixmap::fromImage(
        ImageProcessor::cvMatToQImage(m_maskImage).scaledToWidth(300, Qt::SmoothTransformation));
    imgMask->setPixmap(maskPixmap);
    
    cv::Mat resultRGB;
    cv::cvtColor(m_resultImage, resultRGB, cv::COLOR_BGR2RGB);
    QPixmap resultPixmap = QPixmap::fromImage(
        ImageProcessor::cvMatToQImage(resultRGB).scaledToWidth(300, Qt::SmoothTransformation));
    imgResult->setPixmap(resultPixmap);
    
    // 更新信息
    QString info = QString("轮廓数: %1\n最大轮廓面积: %2")
        .arg(m_processor.getContourCount())
        .arg(m_processor.getLargestContourArea());
    infoLabel->setText(info);
}
