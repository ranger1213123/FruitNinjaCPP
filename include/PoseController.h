#ifndef POSE_CONTROLLER_H
#define POSE_CONTROLLER_H

#include <opencv2/opencv.hpp>
#include <vector>
#include <string>
#include <memory>

// MediaPipe 头文件 - 使用条件编译以支持无 MediaPipe 的情况
#ifdef NO_MEDIAPIPE
    // 如果没有 MediaPipe，使用前向声明
    namespace mediapipe {
        class CalculatorGraph;
        class ImageFrame;
        class NormalizedLandmarkList;
    }
#else
    #include "mediapipe/framework/calculator_framework.h"
    #include "mediapipe/framework/formats/landmark.pb.h"
    #include "mediapipe/framework/formats/image_frame.h"
    #include "mediapipe/framework/formats/image_frame_opencv.h"
    #include "mediapipe/framework/port/parse_text_proto.h"
    #include "mediapipe/framework/port/status.h"
    #include "mediapipe/framework/port/statusor.h"
    #include "mediapipe/framework/formats/detection.pb.h"
    #include "mediapipe/framework/formats/location_data.pb.h"
#endif

// 摄像头和体感参数
const int CAM_WIDTH = 320;
const int CAM_HEIGHT = 240;
const int TRAIL_LENGTH = 3;

struct Point {
    int x, y;
    Point(int x = 0, int y = 0) : x(x), y(y) {}
};

struct PoseResults {
    bool left_wrist_detected;
    bool right_wrist_detected;
    Point left_wrist;
    Point right_wrist;
    float left_visibility;
    float right_visibility;
};

class PoseController {
public:
    PoseController(int game_width, int game_height);
    ~PoseController();
    
    // 获取摄像头帧和姿态检测结果
    bool getFrameAndLandmarks(cv::Mat& frame_rgb, PoseResults& results);
    
    // 更新轨迹
    void updateTrails(const PoseResults& results);
    
    // 获取轨迹
    std::vector<Point> getTrail(const std::string& hand = "right", bool use_smooth = true);
    
    // 释放资源
    void release();
    
    // 平滑点
    static Point smoothPoint(const std::vector<Point>& trail, const Point& new_point, int window = 3);

private:
    cv::VideoCapture cap_;
    int game_width_;
    int game_height_;
    std::vector<Point> wrist_trail_left_;
    std::vector<Point> wrist_trail_right_;
    std::vector<Point> smoothed_trail_left_;
    std::vector<Point> smoothed_trail_right_;
    int trail_length_;
    int smooth_window_;
    
    // MediaPipe 相关
#ifdef NO_MEDIAPIPE
    void* graph_;  // 使用 void* 作为占位符
#else
    std::unique_ptr<mediapipe::CalculatorGraph> graph_;
#endif
    bool mediapipe_initialized_;
    
    // 初始化 MediaPipe
    bool initializeMediaPipe();
    
    // 使用 MediaPipe 检测姿态
    PoseResults detectPoseWithMediaPipe(const cv::Mat& frame_rgb);
    
    // MediaPipe 姿态检测配置
    std::string getPoseGraphConfig();
};

#endif // POSE_CONTROLLER_H
