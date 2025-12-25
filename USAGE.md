# 使用说明

## MediaPipe 集成说明

本项目已完整集成 MediaPipe C++ API 用于姿态检测。代码支持两种模式：

### 1. 完整模式（使用 MediaPipe）

当正确配置 MediaPipe 后，代码会自动使用 MediaPipe 进行实时姿态检测。

**关键特性：**
- 实时检测左右手腕位置
- 自动平滑轨迹
- 支持可见度阈值过滤
- 高性能姿态估计

**使用示例：**
```cpp
#include "PoseController.h"

// 创建姿态控制器
PoseController pose(GAME_WIDTH, GAME_HEIGHT);

// 主循环中
cv::Mat frame_rgb;
PoseResults results;

if (pose.getFrameAndLandmarks(frame_rgb, results)) {
    // 更新轨迹
    pose.updateTrails(results);
    
    // 获取左右手腕轨迹
    auto left_trail = pose.getTrail("left", true);
    auto right_trail = pose.getTrail("right", true);
    
    // 使用轨迹进行游戏逻辑
    if (results.left_wrist_detected) {
        // 左手腕已检测到
        Point left_pos = results.left_wrist;
        // 处理左手腕位置
    }
    
    if (results.right_wrist_detected) {
        // 右手腕已检测到
        Point right_pos = results.right_wrist;
        // 处理右手腕位置
    }
}
```

### 2. 简化模式（无 MediaPipe）

如果未安装 MediaPipe 或定义了 `NO_MEDIAPIPE`，代码会使用简化模式。

**编译时禁用 MediaPipe：**
```bash
cmake .. -DNO_MEDIAPIPE=ON
```

## 数据结构说明

### PoseResults
```cpp
struct PoseResults {
    bool left_wrist_detected;   // 是否检测到左手腕
    bool right_wrist_detected;  // 是否检测到右手腕
    Point left_wrist;           // 左手腕位置（游戏坐标）
    Point right_wrist;          // 右手腕位置（游戏坐标）
    float left_visibility;      // 左手腕可见度 (0.0-1.0)
    float right_visibility;     // 右手腕可见度 (0.0-1.0)
};
```

### Point
```cpp
struct Point {
    int x, y;  // 坐标
};
```

## MediaPipe 关键点索引

MediaPipe 姿态检测返回 33 个关键点，本项目使用：
- **索引 15**: 左手腕 (LEFT_WRIST)
- **索引 16**: 右手腕 (RIGHT_WRIST)

完整的关键点列表请参考 [MediaPipe Pose 文档](https://google.github.io/mediapipe/solutions/pose.html)

## 性能优化建议

1. **轨迹长度**: 默认 `TRAIL_LENGTH = 3`，可根据需要调整
2. **平滑窗口**: 默认 `smooth_window = 3`，增大可提高稳定性但增加延迟
3. **可见度阈值**: 默认 0.5，可在 `detectPoseWithMediaPipe()` 中调整
4. **摄像头分辨率**: 默认 320x240，降低可提高性能

## 故障排除

### MediaPipe 初始化失败

1. 检查 MediaPipe 是否正确安装
2. 确认 `MEDIAPIPE_ROOT` 环境变量设置正确
3. 检查模型文件路径是否正确
4. 查看控制台错误信息

### 检测不到手腕

1. 确保摄像头正常工作
2. 检查光照条件
3. 调整可见度阈值
4. 确保身体在摄像头视野内

### 轨迹不流畅

1. 增加平滑窗口大小
2. 检查摄像头帧率
3. 调整轨迹长度
4. 优化游戏循环性能

