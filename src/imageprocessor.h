#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <opencv2/opencv.hpp>
#include <QImage>
#include <QString>

class ImageProcessor
{
public:
    ImageProcessor();

    // HSV参数结构体
    struct HSVRange {
        int hMin = 0, hMax = 180;
        int sMin = 0, sMax = 30;
        int vMin = 200, vMax = 255;
        int minArea = 500;
        int maxArea = 500000;
    };

    // 从OpenCV Mat转换到QImage
    static QImage cvMatToQImage(const cv::Mat& mat);
    
    // 从QImage转换到OpenCV Mat
    static cv::Mat qImageToCvMat(const QImage& image);

    // 检测物体并返回掩码
    cv::Mat detectObject(const cv::Mat& image, const HSVRange& range);
    
    // 提取物体（应用掩码）
    cv::Mat extractObject(const cv::Mat& image, const cv::Mat& mask);
    
    // 获取轮廓数量（用于调试）
    int getContourCount() const { return m_contourCount; }
    
    // 获取最大轮廓面积
    int getLargestContourArea() const { return m_largestArea; }

private:
    int m_contourCount = 0;
    int m_largestArea = 0;
};

#endif // IMAGEPROCESSOR_H
