#include "Game.h"
#include "ResourceManager.h"
#include <iostream>
#include <random>
#include <vector>
#include <memory>
#include <algorithm>

Game::Game() : window_(nullptr), renderer_(nullptr), running_(false),
               window_width_(GAME_WIDTH + CAM_WIDTH),
               window_height_(std::max(GAME_HEIGHT, CAM_HEIGHT)),
               current_mode_(MENU) {
}

Game::~Game() {
    cleanup();
}

bool Game::initialize() {
    // 初始化SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        std::cerr << "SDL初始化失败: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // 初始化SDL_image
    int img_flags = IMG_INIT_PNG | IMG_INIT_JPG;
    if (!(IMG_Init(img_flags) & img_flags)) {
        std::cerr << "SDL_image初始化失败: " << IMG_GetError() << std::endl;
        return false;
    }
    
    // 初始化SDL_mixer
    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        std::cerr << "SDL_mixer初始化失败: " << Mix_GetError() << std::endl;
        return false;
    }
    
    // 创建窗口
    window_ = SDL_CreateWindow(
        "Fruit Ninja - C++",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        window_width_,
        window_height_,
        SDL_WINDOW_SHOWN
    );
    
    if (!window_) {
        std::cerr << "窗口创建失败: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // 创建渲染器
    renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        std::cerr << "渲染器创建失败: " << SDL_GetError() << std::endl;
        return false;
    }
    
    // 初始化姿态控制器
    try {
        pose_controller_ = std::make_unique<PoseController>(GAME_WIDTH, GAME_HEIGHT);
    } catch (const std::exception& e) {
        std::cerr << "姿态控制器初始化失败: " << e.what() << std::endl;
        return false;
    }
    
    // 设置资源目录
    ResourceManager::getInstance().setResourceDir("resources");
    
    // 初始化主菜单
    main_menu_ = std::make_unique<MainMenu>(renderer_, GAME_WIDTH, GAME_HEIGHT);
    
    running_ = true;
    return true;
}

void Game::run() {
    // 主游戏循环
    while (running_) {
        // 处理事件
        while (SDL_PollEvent(&event_)) {
            if (event_.type == SDL_QUIT) {
                running_ = false;
            }
            
            // 处理鼠标点击（用于菜单选择）
            if (event_.type == SDL_MOUSEBUTTONDOWN && current_mode_ == MENU && main_menu_) {
                int x, y;
                SDL_GetMouseState(&x, &y);
                MainMenu::MenuAction action = main_menu_->checkMouseClick(x, y);
                handleMenuAction(action);
            }
        }
        
        // 获取摄像头帧和姿态检测结果
        cv::Mat frame_rgb;
        PoseResults pose_results;
        bool got_frame = false;
        
        if (pose_controller_ && pose_controller_->getFrameAndLandmarks(frame_rgb, pose_results)) {
            got_frame = true;
            pose_controller_->updateTrails(pose_results);
        }
        
        // 渲染
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
        SDL_RenderClear(renderer_);
        
        if (current_mode_ == MENU) {
            // 主菜单模式
            if (main_menu_) {
                main_menu_->update();
                main_menu_->draw();
                
                // 检查姿态选择
                if (got_frame) {
                    Point left_wrist = pose_results.left_wrist_detected ? 
                                      pose_results.left_wrist : Point(0, 0);
                    Point right_wrist = pose_results.right_wrist_detected ? 
                                       pose_results.right_wrist : Point(0, 0);
                    MainMenu::MenuAction action = main_menu_->checkPoseSelect(left_wrist, right_wrist);
                    if (action != MainMenu::NONE) {
                        handleMenuAction(action);
                    }
                }
            }
        } else if (current_mode_ == PLAYING_NORMAL || current_mode_ == PLAYING_ZEN) {
            // 游戏模式
            if (game_) {
                game_->handleEvents(event_);
                
                if (game_->shouldQuit()) {
                    // 游戏结束，返回菜单
                    game_.reset();
                    current_mode_ = MENU;
                    continue;
                }
                
                game_->update();
                game_->draw();
            }
        }
        
        // 绘制摄像头画面（在主游戏区右侧）
        if (got_frame) {
            drawCameraFrame(frame_rgb);
            
            // 在菜单模式下也显示轨迹（用于调试）
            if (current_mode_ == MENU) {
                auto left_trail = pose_controller_->getTrail("left", true);
                auto right_trail = pose_controller_->getTrail("right", true);
                drawTrail(left_trail, 0, 120, 255);  // 蓝色 - 左手
                drawTrail(right_trail, 255, 60, 60); // 红色 - 右手
            }
        }
        
        SDL_RenderPresent(renderer_);
        
        // 控制帧率
        SDL_Delay(16); // ~60 FPS
    }
}

void Game::handleMenuAction(MainMenu::MenuAction action) {
    switch (action) {
        case MainMenu::NORMAL_GAME:
            game_ = std::make_unique<FruitGame>(renderer_, pose_controller_.get(), 
                                                GAME_WIDTH, GAME_HEIGHT, false);
            current_mode_ = PLAYING_NORMAL;
            break;
            
        case MainMenu::ZEN_MODE:
            game_ = std::make_unique<FruitGame>(renderer_, pose_controller_.get(), 
                                                GAME_WIDTH, GAME_HEIGHT, true);
            current_mode_ = PLAYING_ZEN;
            break;
            
        case MainMenu::QUIT:
            running_ = false;
            break;
            
        case MainMenu::NONE:
            break;
    }
}

void Game::drawCameraFrame(const cv::Mat& frame_rgb) {
    if (frame_rgb.empty()) return;
    
    // 将 OpenCV Mat 转换为 SDL 纹理
    // 注意：需要将 RGB 转换为适合 SDL 的格式
    cv::Mat frame_bgr;
    cv::cvtColor(frame_rgb, frame_bgr, cv::COLOR_RGB2BGR);
    
    // 创建 SDL Surface
    SDL_Surface* surface = SDL_CreateRGBSurfaceFrom(
        frame_bgr.data,
        frame_bgr.cols,
        frame_bgr.rows,
        24,  // 每像素位数
        frame_bgr.step,
        0x0000FF,  // R mask
        0x00FF00,  // G mask
        0xFF0000,  // B mask
        0           // A mask
    );
    
    if (surface) {
        SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer_, surface);
        if (texture) {
            SDL_Rect dst_rect = {GAME_WIDTH, 0, CAM_WIDTH, CAM_HEIGHT};
            SDL_RenderCopy(renderer_, texture, nullptr, &dst_rect);
            SDL_DestroyTexture(texture);
        }
        SDL_FreeSurface(surface);
    }
}

void Game::drawTrail(const std::vector<Point>& trail, Uint8 r, Uint8 g, Uint8 b) {
    if (trail.size() < 2) return;
    
    SDL_SetRenderDrawColor(renderer_, r, g, b, 255);
    
    // 绘制轨迹线
    for (size_t i = 1; i < trail.size(); i++) {
        // 只绘制在主游戏区内的轨迹
        if (trail[i-1].x < GAME_WIDTH && trail[i].x < GAME_WIDTH) {
            SDL_RenderDrawLine(renderer_, 
                trail[i-1].x, trail[i-1].y,
                trail[i].x, trail[i].y);
        }
    }
    
    // 绘制当前手腕位置（圆圈）
    if (!trail.empty() && trail.back().x < GAME_WIDTH) {
        const Point& last = trail.back();
        // 绘制实心圆
        for (int dy = -10; dy <= 10; dy++) {
            for (int dx = -10; dx <= 10; dx++) {
                if (dx*dx + dy*dy <= 100) {
                    SDL_RenderDrawPoint(renderer_, last.x + dx, last.y + dy);
                }
            }
        }
        // 绘制外圈
        SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 128);
        for (int dy = -16; dy <= 16; dy++) {
            for (int dx = -16; dx <= 16; dx++) {
                int dist_sq = dx*dx + dy*dy;
                if (dist_sq >= 256 && dist_sq <= 324) {
                    SDL_RenderDrawPoint(renderer_, last.x + dx, last.y + dy);
                }
            }
        }
    }
}

void Game::cleanup() {
    if (pose_controller_) {
        pose_controller_->release();
    }
    
    ResourceManager::getInstance().cleanup();
    
    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    
    Mix_CloseAudio();
    IMG_Quit();
    SDL_Quit();
}

