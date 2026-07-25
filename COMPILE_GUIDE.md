# Qt5 + MSVC2017 编译指南

## 环境准备

### 1. 安装Visual Studio 2017（如未安装）
- 下载地址：https://visualstudio.microsoft.com/vs/older-downloads/
- 安装时选择"C++桌面开发"工作负载

### 2. 安装Qt 5.12+ with MSVC2017

**官方下载**（推荐）：
```
https://www.qt.io/download-open-source
选择版本：Qt 5.12+ (MSVC 2017)
```

**离线安装包下载**：
```
https://download.qt.io/archive/qt/5.12/5.12.12/
选择：qt-opensource-windows-x86-5.12.12.exe (MSVC版本)
```

### 3. 安装OpenCV

**方法A：预编译二进制包（推荐新手）**

1. 下载：https://opencv.org/releases/
   - 选择 Windows 版本（cv-4.5.0-windows.exe）

2. 运行安装程序：
   ```
   cv-4.5.0-windows.exe
   解压到：C:\opencv（推荐路径）
   ```

3. 设置环境变量（可选但推荐）：
   ```
   OPENCV_DIR = C:\opencv\build\x64\vc15\lib  (for VC2017)
   PATH += C:\opencv\build\x64\vc15\bin
   ```

**方法B：使用vcpkg（高级用户）**

```bash
# 克隆vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg

# 运行bootstrap
.\bootstrap-vcpkg.bat

# 安装OpenCV
.\vcpkg install opencv:x64-windows

# 集成到VS (可选)
.\vcpkg integrate install
```

## 项目配置

### 1. 打开Qt Creator
```
Qt安装目录\Tools\QtCreator\bin\qtcreator.exe
```

### 2. 打开项目
- File → Open File or Project
- 选择 `CarrierDetector.pro`

### 3. 配置编译工具链

1. 点击左下角 "Projects" 选项卡
2. 在 "Build & Run" 中选择 MSVC 2017 工具链
3. 点击 "Configure Project"

### 4. 修改OpenCV路径

编辑 `CarrierDetector.pro`，找到以下部分：

```qmake
# OpenCV Configuration
OPENCV_PATH = C:/opencv

INCLUDEPATH += $${OPENCV_PATH}/include

LIBS += -L$${OPENCV_PATH}/lib \
    -lopencv_core4 \
    -lopencv_imgproc4 \
    -lopencv_highgui4 \
    -lopencv_videoio4
```

**根据你的OpenCV版本修改**：

- 如果OpenCV在 `C:\opencv`：
  ```
  OPENCV_PATH = C:/opencv
  ```
  
- 如果通过vcpkg安装：
  ```
  OPENCV_PATH = C:/vcpkg/installed/x64-windows
  ```

- **库名称根据版本调整**：
  - OpenCV 4.5+: `opencv_core4`, `opencv_imgproc4` 等
  - OpenCV 4.0-4.4: `opencv_core`, `opencv_imgproc` 等
  
  查看你的 `OPENCV_PATH/lib` 目录确认实际的库文件名

## 常见编译错误解决

### 错误1："Cannot find -lopencv_core4"

**原因**：OpenCV库文件名不匹配

**解决**：
1. 打开文件浏览器，进入 `OPENCV_PATH/lib`
2. 查看实际的库文件名（如 `opencv_core.lib`）
3. 在 `.pro` 文件中修正库名称

### 错误2："opencv.hpp: No such file or directory"

**原因**：包含路径不正确

**解决**：
1. 确认 `OPENCV_PATH/include/opencv2/opencv.hpp` 存在
2. 在Qt Creator中，Projects → Build Settings → 检查 INCLUDEPATH
3. 可能需要手动添加路径

### 错误3：链接错误（未定义的引用）

**原因**：库版本不匹配或编译模式不同

**解决**：
1. 确保OpenCV是MSVC2017编译的
2. 检查Debug/Release模式是否一致
3. 如果使用64位Qt，确保OpenCV也是x64版本

### 错误4：Qt5 GUI库链接错误

**解决**：在 `.pro` 文件顶部确保有：
```qmake
QT += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
```

## 编译和运行

### 在Qt Creator中：

1. 按 `Ctrl+B` 编译项目
2. 按 `Ctrl+R` 运行程序

或者：

1. 点击左下角 "Projects" 确保选中 MSVC 2017 Release 构建
2. 点击绿色运行按钮

### 命令行编译（可选）：

```batch
# 打开MSVC 2017开发人员命令提示符

# 进入项目目录
cd path\to\qt-carrier-extractor

# 运行qmake生成makefile
C:\Qt\5.12.X\msvc2017_64\bin\qmake.exe CarrierDetector.pro

# 编译
msbuild CarrierDetector.sln /p:Configuration=Release /p:Platform=x64

# 可执行文件在 release/ 目录下
```

## 部署（发布程序）

编译完成后，需要复制依赖的DLL文件：

1. 在release目录下找到 `CarrierDetector.exe`

2. 使用Qt提供的部署工具：
   ```batch
   cd release
   C:\Qt\5.12.X\msvc2017_64\bin\windeployqt.exe CarrierDetector.exe
   ```

3. 复制OpenCV DLL文件：
   ```batch
   copy C:\opencv\build\x64\vc15\bin\opencv_core4.dll .
   copy C:\opencv\build\x64\vc15\bin\opencv_imgproc4.dll .
   copy C:\opencv\build\x64\vc15\bin\opencv_highgui4.dll .
   copy C:\opencv\build\x64\vc15\bin\opencv_videoio4.dll .
   ```

现在你可以将release文件夹压缩分享，或直接运行exe文件。

## 环境验证

创建一个简单的测试程序验证环境：

```cpp
#include <iostream>
#include <opencv2/opencv.hpp>

int main() {
    std::cout << "OpenCV version: " << CV_VERSION << std::endl;
    return 0;
}
```

如果能编译运行并输出版本号，说明环境配置成功。

## 额外资源

- Qt官方文档：https://doc.qt.io/qt-5/
- OpenCV官方文档：https://docs.opencv.org/
- Qt + OpenCV集成指南：https://wiki.qt.io/Qt_for_beginners
