#include "imageprocessor.h"
#include <opencv2/imgproc.hpp>
#include <opencv2/highgui.hpp>

ImageProcessor::ImageProcessor()
{
}

QImage ImageProcessor::cvMatToQImage(const cv::Mat& mat)
{
    if (mat.empty())
        return QImage();

    if (mat.channels() == 1) {
        // 灰度图
        return QImage((uchar*)mat.data, mat.cols, mat.rows, 
                     mat.step, QImage::Format_Grayscale8).copy();
    } else if (mat.channels() == 3) {
        // BGR转RGB
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);
        return QImage((uchar*)rgb.data, rgb.cols, rgb.rows, 
                     rgb.step, QImage::Format_RGB888).copy();
    } else if (mat.channels() == 4) {
        cv::Mat rgba;
        cv::cvtColor(mat, rgba, cv::COLOR_BGR2RGBA);
        return QImage((uchar*)rgba.data, rgba.cols, rgba.rows, 
                     rgba.step, QImage::Format_RGBA8888).copy();
    }
    return QImage();
}

cv::Mat ImageProcessor::qImageToCvMat(const QImage& image)
{
    if (image.isNull())
        return cv::Mat();

    switch (image.format()) {
    case QImage::Format_Grayscale8:
        return cv::Mat(image.height(), image.width(), CV_8UC1, 
                      (uchar*)image.bits(), image.bytesPerLine()).clone();
    case QImage::Format_RGB888: {
        cv::Mat mat(image.height(), image.width(), CV_8UC3, 
                   (uchar*)image.bits(), image.bytesPerLine());
        cv::Mat bgr;
        cv::cvtColor(mat, bgr, cv::COLOR_RGB2BGR);
        return bgr.clone();
    }
    case QImage::Format_RGBA8888: {
        cv::Mat mat(image.height(), image.width(), CV_8UC4, 
                   (uchar*)image.bits(), image.bytesPerLine());
        cv::Mat bgr;
        cv::cvtColor(mat, bgr, cv::COLOR_RGBA2BGR);
        return bgr.clone();
    }
    default:
        return cv::Mat(image.height(), image.width(), CV_8UC3, 
                      (uchar*)image.bits(), image.bytesPerLine()).clone();
    }
}

cv::Mat ImageProcessor::detectObject(const cv::Mat& image, const HSVRange& range)
{
    if (image.empty())
        return cv::Mat();

    // 转换到HSV色彩空间
    cv::Mat hsv;
    cv::cvtColor(image, hsv, cv::COLOR_BGR2HSV);

    // 根据HSV范围创建掩码
    cv::Mat mask;
    cv::inRange(hsv, 
                cv::Scalar(range.hMin, range.sMin, range.vMin),
                cv::Scalar(range.hMax, range.sMax, range.vMax),
                mask);

    // 形态学操作：闭运算（先膨胀后腐蚀）去除噪声
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::morphologyEx(mask, mask, cv::MORPH_CLOSE, kernel, cv::Point(-1, -1), 2);
    
    // 开运算（先腐蚀后膨胀）
    cv::morphologyEx(mask, mask, cv::MORPH_OPEN, kernel, cv::Point(-1, -1), 1);

    // 检测轮廓
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask.clone(), contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // 创建干净的掩码
    cv::Mat cleanMask = cv::Mat::zeros(mask.size(), CV_8U);
    
    m_contourCount = 0;
    m_largestArea = 0;

    // 按面积过滤轮廓
    for (const auto& contour : contours) {
        double area = cv::contourArea(contour);
        if (area >= range.minArea && area <= range.maxArea) {
            m_contourCount++;
            if (area > m_largestArea)
                m_largestArea = static_cast<int>(area);
            cv::drawContours(cleanMask, std::vector<std::vector<cv::Point>>{contour}, 
                           0, cv::Scalar(255), -1);
        }
    }

    return cleanMask;
}

cv::Mat ImageProcessor::extractObject(const cv::Mat& image, const cv::Mat& mask)
{
    if (image.empty() || mask.empty())
        return cv::Mat();

    // 创建带alpha通道的结果
    cv::Mat result;
    cv::cvtColor(image, result, cv::COLOR_BGR2BGRA);

    // 应用掩码到alpha通道
    for (int y = 0; y < image.rows; y++) {
        for (int x = 0; x < image.cols; x++) {
            if (mask.at<uchar>(y, x) == 0) {
                result.at<cv::Vec4b>(y, x)[3] = 0;  // 设置alpha为0（透明）
            }
        }
    }

    return result;
}
