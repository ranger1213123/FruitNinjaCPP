# 体感交互水果忍者

这是一个体感交互水果忍者游戏，使用 SDL2 作为图形库，OpenCV 用于摄像头处理

## 依赖项

### 必需库
- **SDL2** - 图形和窗口管理
- **SDL2_image** - 图像加载
- **SDL2_mixer** - 音频播放
- **OpenCV** - 摄像头和图像处理
- **CMake** (3.10+) - 构建系统

### 姿态检测库
- **MediaPipe C++ API** - 用于体感控制

## 构建说明

### Windows

1. 安装依赖:
   - 下载 SDL2 开发库: https://www.libsdl.org/download-2.0.php
   - 下载 OpenCV: https://opencv.org/releases/
   - 使用 vcpkg 安装依赖:
     ```bash
     vcpkg install sdl2 sdl2-image sdl2-mixer opencv
     ```

2. 配置 CMake:
   ```bash
   mkdir build
   cd build
   cmake .. -DCMAKE_TOOLCHAIN_FILE=[vcpkg根目录]/scripts/buildsystems/vcpkg.cmake
   ```

3. 编译:
   ```bash
   cmake --build . --config Release
   ```

### Linux

1. 安装依赖:
   ```bash
   sudo apt-get install libsdl2-dev libsdl2-image-dev libsdl2-mixer-dev libopencv-dev cmake
   ```

2. 构建:
   ```bash
   mkdir build
   cd build
   cmake ..
   make
   ```

### macOS

1. 使用 Homebrew 安装依赖:
   ```bash
   brew install sdl2 sdl2_image sdl2_mixer opencv cmake
   ```

2. 构建:
   ```bash
   mkdir build
   cd build
   cmake ..
   make
   ```

## 运行

1. 确保资源文件在 `resources` 目录下:
   - `images/` - 游戏图片
   - `sound/` - 游戏音效

2. 运行可执行文件:
   ```bash
   ./bin/FruitNinjaCpp
   ```

## 项目结构

```
FruitNinjaCpp/
├── include/          # 头文件
│   ├── Game.h
│   ├── Fruit.h
│   ├── KnifeTrail.h
│   ├── PoseController.h
│   └── ResourceManager.h
├── src/              # 源文件
│   ├── main.cpp
│   ├── Game.cpp
│   ├── Fruit.cpp
│   ├── KnifeTrail.cpp
│   ├── PoseController.cpp
│   └── ResourceManager.cpp
├── resources/        # 游戏资源
│   ├── images/
│   └── sound/
├── CMakeLists.txt
└── README.md
```

## MediaPipe 安装和配置

### 安装 MediaPipe

1. **使用 Bazel 构建 MediaPipe**:
   ```bash
   git clone https://github.com/google/mediapipe.git
   cd mediapipe
   bazel build -c opt --define MEDIAPIPE_DISABLE_GPU=1 mediapipe/examples/desktop/pose_tracking:pose_tracking_cpu
   ```

2. **设置环境变量**:
   ```bash
   export MEDIAPIPE_ROOT=/path/to/mediapipe
   ```

3. **配置 CMake**:
   ```bash
   cmake .. -DMEDIAPIPE_ROOT=/path/to/mediapipe
   ```

### 不使用 MediaPipe

如果不想使用 MediaPipe，可以编译时定义 `NO_MEDIAPIPE`:
```bash
cmake .. -DNO_MEDIAPIPE=ON
```

代码会自动使用简化模式，但姿态检测功能将不可用

## 注意事项

1. **姿态检测**: 代码已集成 MediaPipe C++ API。如果没有安装 MediaPipe，代码会使用简化模式（定义 NO_MEDIAPIPE 宏）。

2. **资源路径**: 确保资源文件路径正确。代码会尝试多个路径来查找资源。

3. **性能**: C++ 版本应该比 Python 版本有更好的性能，特别是在处理大量水果和实时渲染时。

## 与 Python 版本的差异

- 使用 SDL2 替代 Pygame
- 使用 OpenCV C++ API 替代 Python OpenCV
- 姿态检测需要手动集成 MediaPipe C++ 或使用其他姿态估计库
- 资源管理使用单例模式


