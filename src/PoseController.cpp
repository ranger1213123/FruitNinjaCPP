#include "PoseController.h"
#include <iostream>
#include <algorithm>
#include <stdexcept>
#include <chrono>

PoseController::PoseController(int game_width, int game_height)
    : game_width_(game_width), game_height_(game_height),
      trail_length_(TRAIL_LENGTH), smooth_window_(3),
      mediapipe_initialized_(false) {
    cap_.open(0);
    if (!cap_.isOpened()) {
        throw std::runtime_error("无法打开摄像头");
    }
    cap_.set(cv::CAP_PROP_FRAME_WIDTH, CAM_WIDTH);
    cap_.set(cv::CAP_PROP_FRAME_HEIGHT, CAM_HEIGHT);
    cap_.set(cv::CAP_PROP_FPS, 30);
    cap_.set(cv::CAP_PROP_BUFFERSIZE, 1);
    
    // 初始化 MediaPipe
    if (!initializeMediaPipe()) {
        std::cerr << "警告: MediaPipe 初始化失败，将使用简化模式" << std::endl;
    }
}

PoseController::~PoseController() {
    release();
}

void PoseController::release() {
#ifndef NO_MEDIAPIPE
    if (graph_) {
        graph_->CloseInputStream("input_video");
        graph_->WaitUntilDone();
    }
    graph_.reset();
#endif
    
    if (cap_.isOpened()) {
        cap_.release();
    }
}

bool PoseController::initializeMediaPipe() {
#ifdef NO_MEDIAPIPE
    std::cerr << "MediaPipe 未编译，使用简化模式" << std::endl;
    return false;
#else
    try {
        // 创建 MediaPipe 计算图
        graph_ = std::make_unique<mediapipe::CalculatorGraph>();
        
        // 获取姿态检测配置
        std::string config = getPoseGraphConfig();
        
        // 解析配置
        mediapipe::CalculatorGraphConfig graph_config;
        if (!mediapipe::ParseTextProto<mediapipe::CalculatorGraphConfig>(config, &graph_config).ok()) {
            std::cerr << "无法解析 MediaPipe 配置" << std::endl;
            return false;
        }
        
        // 初始化计算图
        auto status = graph_->Initialize(graph_config);
        if (!status.ok()) {
            std::cerr << "MediaPipe 初始化失败: " << status.message() << std::endl;
            return false;
        }
        
        // 启动计算图
        status = graph_->StartRun({});
        if (!status.ok()) {
            std::cerr << "MediaPipe 启动失败: " << status.message() << std::endl;
            return false;
        }
        
        mediapipe_initialized_ = true;
        return true;
    } catch (const std::exception& e) {
        std::cerr << "MediaPipe 初始化异常: " << e.what() << std::endl;
        return false;
    }
#endif
}

std::string PoseController::getPoseGraphConfig() {
    // MediaPipe Pose 检测的配置
    // 使用标准的 MediaPipe Pose 计算图
    return R"(
        input_stream: "input_video"
        output_stream: "pose_landmarks"
        
        node {
          calculator: "FlowLimiterCalculator"
          input_stream: "input_video"
          input_stream: "FINISHED:pose_landmarks"
          input_stream_info: {
            tag_index: "FINISHED"
            back_edge: true
          }
          output_stream: "throttled_input_video"
        }
        
        node {
          calculator: "ImageTransformationCalculator"
          input_stream: "IMAGE:throttled_input_video"
          output_stream: "IMAGE:transformed_input_video"
          node_options: {
            [type.googleapis.com/mediapipe.ImageTransformationCalculatorOptions] {
              output_width: 256
              output_height: 256
              rotation_mode: ROTATION_DEGREES_0
              flip_horizontally: false
              flip_vertically: false
            }
          }
        }
        
        node {
          calculator: "PoseLandmarkCpu"
          input_stream: "IMAGE:transformed_input_video"
          output_stream: "LANDMARKS:pose_landmarks"
          node_options: {
            [type.googleapis.com/mediapipe.PoseLandmarkerOptions] {
              base_options {
                model_asset_path: "pose_landmark_lite.tflite"
              }
              min_pose_detection_confidence: 0.5
              min_pose_presence_confidence: 0.5
              min_tracking_confidence: 0.5
            }
          }
        }
    )";
}

bool PoseController::getFrameAndLandmarks(cv::Mat& frame_rgb, PoseResults& results) {
    cv::Mat frame;
    if (!cap_.read(frame)) {
        return false;
    }
    
    // 水平翻转
    cv::flip(frame, frame, 1);
    
    // BGR转RGB
    cv::cvtColor(frame, frame_rgb, cv::COLOR_BGR2RGB);
    
    // 使用 MediaPipe 检测姿态
    if (mediapipe_initialized_) {
        results = detectPoseWithMediaPipe(frame_rgb);
    } else {
        // 降级方案：返回空结果
        results.left_wrist_detected = false;
        results.right_wrist_detected = false;
    }
    
    return true;
}

PoseResults PoseController::detectPoseWithMediaPipe(const cv::Mat& frame_rgb) {
    PoseResults results;
    results.left_wrist_detected = false;
    results.right_wrist_detected = false;
    
#ifdef NO_MEDIAPIPE
    // 如果没有 MediaPipe，返回空结果
    return results;
#else
    try {
        // 将 OpenCV Mat 转换为 MediaPipe ImageFrame
        auto input_frame = std::make_unique<mediapipe::ImageFrame>(
            mediapipe::ImageFormat::SRGB, 
            frame_rgb.cols, 
            frame_rgb.rows,
            mediapipe::ImageFrame::kDefaultAlignmentBoundary
        );
        
        cv::Mat input_mat = mediapipe::formats::MatView(input_frame.get());
        frame_rgb.copyTo(input_mat);
        
        // 创建时间戳
        auto timestamp = std::chrono::duration_cast<std::chrono::microseconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
        
        // 发送帧到 MediaPipe (使用 input_video 作为输入流名称)
        auto status = graph_->AddPacketToInputStream(
            "input_video",
            mediapipe::Adopt(input_frame.release()).At(mediapipe::Timestamp(timestamp))
        );
        
        if (!status.ok()) {
            std::cerr << "发送帧到 MediaPipe 失败: " << status.message() << std::endl;
            return results;
        }
        
        // 获取输出结果
        mediapipe::Packet packet;
        auto poller = graph_->GetOutputStreamPoller("pose_landmarks");
        if (poller && poller->Next(&packet)) {
            const auto& landmarks = packet.Get<mediapipe::NormalizedLandmarkList>();
            
            if (landmarks.landmark_size() > 0) {
                // MediaPipe 关键点索引:
                // 15 = 左手腕 (LEFT_WRIST)
                // 16 = 右手腕 (RIGHT_WRIST)
                
                // 检测左手腕
                if (landmarks.landmark_size() > 15) {
                    const auto& left_wrist = landmarks.landmark(15);
                    if (left_wrist.visibility() > 0.5) {
                        results.left_wrist_detected = true;
                        results.left_wrist.x = (int)(left_wrist.x() * game_width_);
                        results.left_wrist.y = (int)(left_wrist.y() * game_height_);
                        results.left_visibility = left_wrist.visibility();
                    }
                }
                
                // 检测右手腕
                if (landmarks.landmark_size() > 16) {
                    const auto& right_wrist = landmarks.landmark(16);
                    if (right_wrist.visibility() > 0.5) {
                        results.right_wrist_detected = true;
                        results.right_wrist.x = (int)(right_wrist.x() * game_width_);
                        results.right_wrist.y = (int)(right_wrist.y() * game_height_);
                        results.right_visibility = right_wrist.visibility();
                    }
                }
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "MediaPipe 检测异常: " << e.what() << std::endl;
    }
    
    return results;
#endif
}

void PoseController::updateTrails(const PoseResults& results) {
    // 如果没检测到手腕，清空轨迹
    if (!results.left_wrist_detected) {
        wrist_trail_left_.clear();
        smoothed_trail_left_.clear();
    }
    if (!results.right_wrist_detected) {
        wrist_trail_right_.clear();
        smoothed_trail_right_.clear();
    }
    
    // 更新左手腕轨迹
    if (results.left_wrist_detected) {
        Point left_wrist = results.left_wrist;
        wrist_trail_left_.push_back(left_wrist);
        if (wrist_trail_left_.size() > trail_length_) {
            wrist_trail_left_.erase(wrist_trail_left_.begin());
        }
        Point smoothed_left = smoothPoint(smoothed_trail_left_, left_wrist, smooth_window_);
        smoothed_trail_left_.push_back(smoothed_left);
        if (smoothed_trail_left_.size() > trail_length_) {
            smoothed_trail_left_.erase(smoothed_trail_left_.begin());
        }
    }
    
    // 更新右手腕轨迹
    if (results.right_wrist_detected) {
        Point right_wrist = results.right_wrist;
        wrist_trail_right_.push_back(right_wrist);
        if (wrist_trail_right_.size() > trail_length_) {
            wrist_trail_right_.erase(wrist_trail_right_.begin());
        }
        Point smoothed_right = smoothPoint(smoothed_trail_right_, right_wrist, smooth_window_);
        smoothed_trail_right_.push_back(smoothed_right);
        if (smoothed_trail_right_.size() > trail_length_) {
            smoothed_trail_right_.erase(smoothed_trail_right_.begin());
        }
    }
}

std::vector<Point> PoseController::getTrail(const std::string& hand, bool use_smooth) {
    if (hand == "right") {
        return use_smooth ? smoothed_trail_right_ : wrist_trail_right_;
    } else {
        return use_smooth ? smoothed_trail_left_ : wrist_trail_left_;
    }
}

Point PoseController::smoothPoint(const std::vector<Point>& trail, const Point& new_point, int window) {
    if (trail.empty()) {
        return new_point;
    }
    
    std::vector<Point> temp_trail;
    int start = std::max(0, (int)trail.size() - (window - 1));
    for (int i = start; i < (int)trail.size(); i++) {
        temp_trail.push_back(trail[i]);
    }
    temp_trail.push_back(new_point);
    
    int avg_x = 0, avg_y = 0;
    for (const auto& p : temp_trail) {
        avg_x += p.x;
        avg_y += p.y;
    }
    avg_x /= temp_trail.size();
    avg_y /= temp_trail.size();
    
    return Point(avg_x, avg_y);
}

