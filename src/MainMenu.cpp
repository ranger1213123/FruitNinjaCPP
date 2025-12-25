#include "MainMenu.h"
#include "ResourceManager.h"
#include "PoseController.h"
#include <cmath>
#include <algorithm>
#include <iostream>

MainMenu::MainMenu(SDL_Renderer* renderer, int game_width, int game_height)
    : renderer_(renderer), game_width_(game_width), game_height_(game_height),
      background_(nullptr), logo_(nullptr), ninja_(nullptr),
      anim_time_(0.0f), ninja_y_(-150.0f), logo_y_(-100.0f),
      target_y_ninja_(180.0f), target_y_logo_(70.0f), mask_alpha_(255) {
    
    ResourceManager& rm = ResourceManager::getInstance();
    
    // 加载背景
    background_ = rm.loadImage("images/background.jpg", renderer_, game_width_, game_height_);
    
    // 加载logo
    logo_ = rm.loadImage("images/logo.png", renderer_, 300, 100);
    
    // 加载忍者
    ninja_ = rm.loadImage("images/ninja.png", renderer_, 260, 140);
    
    // 创建按钮
    Button btn1, btn2, btn3;
    
    // 禅模式按钮
    btn1.base_image_ = rm.loadImage("images/dojo.png", renderer_, 120, 120);
    btn1.fruit_image_ = rm.loadImage("images/fruit/peach.png", renderer_, 60, 60);
    btn1.center_x_ = game_width_ / 2 - 200;
    btn1.center_y_ = game_height_ / 2 + 100;
    btn1.action_ = ZEN_MODE;
    
    // 普通游戏按钮
    btn2.base_image_ = rm.loadImage("images/new-game.png", renderer_, 120, 120);
    btn2.fruit_image_ = rm.loadImage("images/fruit/sandia.png", renderer_, 60, 60);
    btn2.center_x_ = game_width_ / 2;
    btn2.center_y_ = game_height_ / 2 + 100;
    btn2.action_ = NORMAL_GAME;
    
    // 退出按钮
    btn3.base_image_ = rm.loadImage("images/quit.png", renderer_, 120, 120);
    btn3.fruit_image_ = rm.loadImage("images/fruit/boom.png", renderer_, 60, 60);
    btn3.center_x_ = game_width_ / 2 + 200;
    btn3.center_y_ = game_height_ / 2 + 100;
    btn3.action_ = QUIT;
    
    buttons_.push_back(btn1);
    buttons_.push_back(btn2);
    buttons_.push_back(btn3);
}

MainMenu::~MainMenu() {
    // SDL_Texture由ResourceManager管理
}

float MainMenu::bounceIn(float t, float target) {
    float amplitude = 60.0f;
    float damping = 0.9f;
    float freq = 0.3f;
    float offset = amplitude * std::sin(freq * t) * std::pow(damping, t);
    return target + offset;
}

void MainMenu::update() {
    anim_time_ += 1.0f / 60.0f; // 假设60fps
    
    if (anim_time_ < 60.0f) {
        ninja_y_ = bounceIn(anim_time_, target_y_ninja_);
        logo_y_ = bounceIn(anim_time_, target_y_logo_);
    }
    
    if (mask_alpha_ > 0) {
        mask_alpha_ -= 4;
        if (mask_alpha_ < 0) mask_alpha_ = 0;
    }
    
    // 更新按钮旋转
    for (auto& btn : buttons_) {
        btn.angle_ += 2.0f;
        if (btn.angle_ >= 360.0f) btn.angle_ -= 360.0f;
    }
}

void MainMenu::draw() {
    // 绘制背景
    if (background_) {
        SDL_Rect bg_rect = {0, 0, game_width_, game_height_};
        SDL_RenderCopy(renderer_, background_, nullptr, &bg_rect);
    } else {
        SDL_SetRenderDrawColor(renderer_, 100, 150, 200, 255);
        SDL_Rect bg_rect = {0, 0, game_width_, game_height_};
        SDL_RenderFillRect(renderer_, &bg_rect);
    }
    
    // 绘制logo
    if (logo_) {
        int logo_w, logo_h;
        SDL_QueryTexture(logo_, nullptr, nullptr, &logo_w, &logo_h);
        SDL_Rect logo_rect = {
            game_width_ / 2 - logo_w / 2,
            (int)logo_y_ - logo_h / 2,
            logo_w,
            logo_h
        };
        SDL_RenderCopy(renderer_, logo_, nullptr, &logo_rect);
    }
    
    // 绘制忍者
    if (ninja_) {
        int ninja_w, ninja_h;
        SDL_QueryTexture(ninja_, nullptr, nullptr, &ninja_w, &ninja_h);
        SDL_Rect ninja_rect = {
            game_width_ / 2 - ninja_w / 2,
            (int)ninja_y_ - ninja_h / 2,
            ninja_w,
            ninja_h
        };
        SDL_RenderCopy(renderer_, ninja_, nullptr, &ninja_rect);
    }
    
    // 绘制按钮
    for (const auto& btn : buttons_) {
        if (btn.base_image_) {
            int btn_w, btn_h;
            SDL_QueryTexture(btn.base_image_, nullptr, nullptr, &btn_w, &btn_h);
            SDL_Rect btn_rect = {
                btn.center_x_ - btn_w / 2,
                btn.center_y_ - btn_h / 2,
                btn_w,
                btn_h
            };
            SDL_RenderCopy(renderer_, btn.base_image_, nullptr, &btn_rect);
        }
        
        // 绘制旋转的水果图标
        if (btn.fruit_image_) {
            // 简化：直接绘制，不旋转（SDL旋转需要额外处理）
            int fruit_w, fruit_h;
            SDL_QueryTexture(btn.fruit_image_, nullptr, nullptr, &fruit_w, &fruit_h);
            SDL_Rect fruit_rect = {
                btn.center_x_ - fruit_w / 2,
                btn.center_y_ - fruit_h / 2,
                fruit_w,
                fruit_h
            };
            SDL_RenderCopy(renderer_, btn.fruit_image_, nullptr, &fruit_rect);
        }
    }
    
    // 绘制遮罩
    if (mask_alpha_ > 0) {
        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, mask_alpha_);
        SDL_Rect mask_rect = {0, 0, game_width_, game_height_};
        SDL_RenderFillRect(renderer_, &mask_rect);
        SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_NONE);
    }
}

bool MainMenu::checkButtonHover(const Button& btn, int x, int y) {
    if (!btn.base_image_) return false;
    
    int btn_w, btn_h;
    SDL_QueryTexture(btn.base_image_, nullptr, nullptr, &btn_w, &btn_h);
    
    int left = btn.center_x_ - btn_w / 2;
    int right = btn.center_x_ + btn_w / 2;
    int top = btn.center_y_ - btn_h / 2;
    int bottom = btn.center_y_ + btn_h / 2;
    
    return (x >= left && x <= right && y >= top && y <= bottom);
}

MainMenu::MenuAction MainMenu::checkPoseSelect(const Point& left_wrist, const Point& right_wrist) {
    MenuAction selected_action = NONE;
    
    // 优先使用右手腕，如果没有则使用左手腕
    Point wrist = right_wrist;
    if (wrist.x == 0 && wrist.y == 0) {
        wrist = left_wrist;
    }
    
    if (wrist.x == 0 && wrist.y == 0) {
        // 重置所有按钮的hover计数
        for (auto& btn : buttons_) {
            btn.hover_frames_ = 0;
        }
        return NONE;
    }
    
    for (size_t i = 0; i < buttons_.size(); i++) {
        if (checkButtonHover(buttons_[i], wrist.x, wrist.y)) {
            buttons_[i].hover_frames_++;
            // 其他按钮计数清零
            for (size_t j = 0; j < buttons_.size(); j++) {
                if (j != i) {
                    buttons_[j].hover_frames_ = 0;
                }
            }
            
            if (buttons_[i].hover_frames_ >= HOVER_THRESHOLD) {
                selected_action = buttons_[i].action_;
                buttons_[i].hover_frames_ = 0; // 选中后重置
            }
            break;
        } else {
            buttons_[i].hover_frames_ = 0;
        }
    }
    
    return selected_action;
}

MainMenu::MenuAction MainMenu::checkMouseClick(int x, int y) {
    for (const auto& btn : buttons_) {
        if (checkButtonHover(btn, x, y)) {
            return btn.action_;
        }
    }
    return NONE;
}

