# SuperVINS 跨平台构建指南

## 系统要求

### Ubuntu 20.04/22.04

```bash
# 1. 安装基础依赖
sudo apt update
sudo apt install build-essential cmake git

# 2. 安装Eigen3
sudo apt install libeigen3-dev

# 3. 安装OpenCV
sudo apt install libopencv-dev
# 或者从源码编译OpenCV 4.x以获得更好性能

# 4. 安装Ceres Solver
sudo apt install libceres-dev
# 或者从源码编译最新版本：
# git clone https://ceres-solver.googlesource.com/ceres-solver
# cd ceres-solver && mkdir build && cd build
# cmake .. && make -j$(nproc) && sudo make install

# 5. 下载ONNX Runtime
wget https://github.com/microsoft/onnxruntime/releases/download/v1.16.3/onnxruntime-linux-x64-1.16.3.tgz
tar -xzf onnxruntime-linux-x64-1.16.3.tgz
export ONNXRUNTIME_ROOTDIR=$(pwd)/onnxruntime-linux-x64-1.16.3
```

### Windows (MSVC 2019/2022)

#### 方法1：使用vcpkg（推荐）

```powershell
# 1. 安装vcpkg
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
.\vcpkg integrate install

# 2. 安装依赖
.\vcpkg install eigen3:x64-windows opencv:x64-windows ceres:x64-windows

# 3. 下载ONNX Runtime Windows版
# 访问 https://github.com/microsoft/onnxruntime/releases
# 下载 onnxruntime-win-x64-1.16.3.zip 并解压
# 设置环境变量：
$env:ONNXRUNTIME_ROOTDIR = "C:\path\to\onnxruntime-win-x64-1.16.3"
```

#### 方法2：手动安装

1. **Eigen3**: 从 https://eigen.tuxfamily.org 下载，解压到某目录
2. **OpenCV**: 从 https://opencv.org/releases 下载Windows版
3. **Ceres**: 从源码编译或使用vcpkg
4. **ONNX Runtime**: 从GitHub releases下载Windows二进制文件

## 构建步骤

### Ubuntu

```bash
cd supervins
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release \
         -DONNXRUNTIME_ROOTDIR=/path/to/onnxruntime-linux-x64-1.16.3
make -j$(nproc)
```

### Windows

```powershell
cd supervins
mkdir build && cd build

# 使用Visual Studio 2019
cmake .. -G "Visual Studio 16 2019" -A x64 `
         -DONNXRUNTIME_ROOTDIR="C:\path\to\onnxruntime-win-x64-1.16.3"

# 或使用Visual Studio 2022
# cmake .. -G "Visual Studio 17 2022" -A x64 `
#          -DONNXRUNTIME_ROOTDIR="C:\path\to\onnxruntime-win-x64-1.16.3"

# 编译
cmake --build . --config Release
```

## 运行

### Ubuntu

```bash
./build/supervins \
    config/euroc/euroc_mono_imu_config.yaml \
    /path/to/EUROC_dataset/V2_01_easy/mav0
```

### Windows

```powershell
.\build\Release\supervins.exe `
    config\euroc\euroc_mono_imu_config.yaml `
    C:\data\EUROC\V2_01_easy\mav0
```

## EUROC数据集格式

程序期望以下目录结构：

```
mav0/
├── cam0/
│   ├── data.csv          # 时间戳文件
│   └── data/             # PNG图像文件
│       ├── 1403636579763555584.png
│       └── ...
├── cam1/                 # 双目模式时需要
│   ├── data.csv
│   └── data/
└── imu0/
    └── data.csv          # IMU数据文件
```

### data.csv 格式

**图像时间戳文件** (cam0/data.csv):
```
#timestamp [ns],filename
1403636579763555584,cam0/data/1403636579763555584.png
```

**IMU数据文件** (imu0/data.csv):
```
#timestamp [ns],w_x [rad s^-1],w_y,w_z,a_x [m s^-2],a_y,a_z
1403636579763555584,-0.015625,0.03125,0.03125,0.118896,0.187744,9.871008
```

## 输出结果

程序会在配置文件中指定的输出目录生成：

- `vio.csv` - EUROC格式轨迹文件
  ```
  #timestamp,px,py,pz,qw,qx,qy,qz,vx,vy,vz
  1403636580263555584,0.123,0.456,0.789,1.0,0.0,0.0,0.0,0.1,0.2,0.3
  ```

## 常见问题

### CMake找不到OpenCV

**Ubuntu**:
```bash
sudo apt install libopencv-dev
# 或指定OpenCV路径：
cmake .. -DOpenCV_DIR=/path/to/opencv/lib/cmake/opencv4
```

**Windows**:
```powershell
cmake .. -DOpenCV_DIR=C:\opencv\build\x64\vc15\lib
```

### CMake找不到Eigen3

```bash
# Ubuntu
sudo apt install libeigen3-dev

# Windows vcpkg
vcpkg install eigen3:x64-windows
```

### CMake找不到Ceres

```bash
# Ubuntu
sudo apt install libceres-dev

# Windows vcpkg  
vcpkg install ceres:x64-windows
```

### ONNX Runtime路径错误

确保 `ONNXRUNTIME_ROOTDIR` 指向解压后的ONNX Runtime根目录，该目录应包含：
- `include/` - 头文件
- `lib/` - 库文件（onnxruntime.lib 或 libonnxruntime.so）

## 开发

### 代码结构

```
supervins/
├── CMakeLists.txt              # 主CMake文件
├── include/supervins/
│   ├── logging/logger.h        # 日志系统
│   ├── io/                     # 数据输入输出
│   │   ├── data_types.h
│   │   ├── euroc_loader.h
│   │   ├── config_loader.h
│   │   └── output_writer.h
│   └── ...                     # 其他头文件
├── src/
│   ├── main.cpp                # 主程序入口
│   ├── logging/
│   ├── io/
│   ├── estimator/              # 核心估计器
│   ├── factor/                 # Ceres优化因子
│   ├── feature_tracker/        # 特征跟踪
│   └── ...
├── config/                     # 配置文件
└── weights_dpl/                # 深度学习模型权重
```

### 添加新数据集支持

在 `include/supervins/io/` 下创建新的数据加载器：

```cpp
class CustomDataLoader {
public:
    bool load(const std::string& path);
    bool hasNext() const;
    ImageData nextImage();
    ImuData nextImu();
};
```

然后在 `main.cpp` 中使用新的加载器替换EUROC加载器。
