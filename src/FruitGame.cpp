#include "FruitGame.h"
#include "ResourceManager.h"
#include "PoseController.h"
#include <random>
#include <algorithm>
#include <iostream>
#include <cmath>

FruitGame::FruitGame(SDL_Renderer* renderer, PoseController* pose_controller,
                     int game_width, int game_height, bool zen_mode)
    : renderer_(renderer), pose_controller_(pose_controller),
      game_width_(game_width), game_height_(game_height), zen_mode_(zen_mode),
      state_(START_SCENE), should_quit_(false),
      background_(nullptr), flash_(nullptr), score_icon_(nullptr),
      throw_sound_(nullptr), cut_sound_(nullptr), boom_sound_(nullptr), start_sound_(nullptr),
      score_(0), lives_(3), max_lives_(3), spawn_timer_(0), combo_count_(0),
      flash_time_(0), flash_x_(0), flash_y_(0) {
    
    ResourceManager& rm = ResourceManager::getInstance();
    
    // 加载背景
    background_ = rm.loadImage("images/background.jpg", renderer_, game_width_, game_height_);
    
    // 加载flash
    flash_ = rm.loadImage("images/flash.png", renderer_, 140, 80);
    
    // 加载分数图标
    score_icon_ = rm.loadImage("images/score.png", renderer_, 100, 40);
    
    // 加载生命值图标
    life_imgs_.push_back(rm.loadImage("images/x.png", renderer_, 30, 30));
    life_imgs_.push_back(rm.loadImage("images/x.png", renderer_, 30, 30));
    life_imgs_.push_back(rm.loadImage("images/x.png", renderer_, 30, 30));
    
    life_lost_imgs_.push_back(rm.loadImage("images/xf.png", renderer_, 30, 30));
    life_lost_imgs_.push_back(rm.loadImage("images/xf.png", renderer_, 30, 30));
    life_lost_imgs_.push_back(rm.loadImage("images/xf.png", renderer_, 30, 30));
    
    // 加载音效
    throw_sound_ = rm.loadSound("throw.mp3");
    cut_sound_ = rm.loadSound("splatter.mp3");
    boom_sound_ = rm.loadSound("boom.mp3");
    start_sound_ = rm.loadSound("start.mp3");
    
    // 初始化爆炸动画（简化：使用单帧，实际应该加载GIF）
    std::vector<SDL_Texture*> boom_frames;
    SDL_Texture* boom_frame = rm.loadImage("images/boom.gif", renderer_, 100, 100);
    if (boom_frame) {
        boom_frames.push_back(boom_frame);
    }
    explosion_.setFrames(boom_frames);
    
    // 初始化水果名称列表
    fruit_names_ = {
        "apple", "banana", "basaha", "peach", "sandia"
    };
    
    // 禅模式：无限生命
    if (zen_mode_) {
        lives_ = 999;
        max_lives_ = 999;
    }
}

FruitGame::~FruitGame() {
    // 资源由ResourceManager管理
}

void FruitGame::reset() {
    fruits_.clear();
    knife_trail_.clear();
    score_ = 0;
    lives_ = zen_mode_ ? 999 : 3;
    max_lives_ = zen_mode_ ? 999 : 3;
    spawn_timer_ = 0;
    combo_count_ = 0;
    state_ = START_SCENE;
    should_quit_ = false;
}

void FruitGame::spawnFruit(int count) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> name_dist(0, (int)fruit_names_.size() - 1);
    
    for (int i = 0; i < count; i++) {
        std::string name = fruit_names_[name_dist(gen)];
        auto fruit = std::make_unique<Fruit>(name, renderer_);
        fruits_.push_back(std::move(fruit));
    }
    
    // 播放投掷音效
    if (throw_sound_) {
        Mix_PlayChannel(-1, throw_sound_, 0);
    }
}

void FruitGame::playStartScene() {
    if (start_sound_) {
        Mix_PlayChannel(-1, start_sound_, 0);
    }
    
    Uint32 start_time = SDL_GetTicks();
    // 简化：固定3秒开始场景
    Uint32 duration = 3000;
    
    while (SDL_GetTicks() - start_time < duration) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                should_quit_ = true;
                return;
            }
        }
        
        // 绘制背景
        if (background_) {
            SDL_Rect bg_rect = {0, 0, game_width_, game_height_};
            SDL_RenderCopy(renderer_, background_, nullptr, &bg_rect);
        }
        
        // 简化：显示"准备开始"文字（实际应该显示timer.gif）
        SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 255);
        SDL_RenderPresent(renderer_);
        
        SDL_Delay(16); // ~60fps
    }
    
    state_ = PLAYING;
}

void FruitGame::showGameOver() {
    // 简化：显示游戏结束（实际应该显示gameover.gif动画）
    Uint32 start_time = SDL_GetTicks();
    
    while (SDL_GetTicks() - start_time < 2000) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) {
                should_quit_ = true;
                return;
            }
        }
        
        if (background_) {
            SDL_Rect bg_rect = {0, 0, game_width_, game_height_};
            SDL_RenderCopy(renderer_, background_, nullptr, &bg_rect);
        }
        
        SDL_SetRenderDrawColor(renderer_, 255, 0, 0, 255);
        SDL_RenderPresent(renderer_);
        
        SDL_Delay(16);
    }
    
    should_quit_ = true;
}

void FruitGame::updateFruits() {
    int missed_count = 0;
    
    for (auto it = fruits_.begin(); it != fruits_.end();) {
        auto& fruit = *it;
        fruit->update();
        
        // 检查是否错过水果
        if (fruit->getY() > game_height_ + 30 && 
            !fruit->isCut() && 
            fruit->peakReached() && 
            !fruit->isBoom() && 
            fruit->isAlive()) {
            missed_count++;
            fruit.reset();
            it = fruits_.erase(it);
        } else if (!fruit->isAlive()) {
            it = fruits_.erase(it);
        } else {
            ++it;
        }
    }
    
    // 扣除生命值
    if (missed_count > 0 && !zen_mode_) {
        lives_ -= missed_count;
        combo_count_ = 0;
        
        if (lives_ <= 0) {
            state_ = GAME_OVER;
        }
    }
}

void FruitGame::checkCollisions() {
    // 获取手腕轨迹
    cv::Mat frame_rgb;
    PoseResults pose_results;
    
    if (!pose_controller_ || !pose_controller_->getFrameAndLandmarks(frame_rgb, pose_results)) {
        return;
    }
    
    // 更新轨迹
    pose_controller_->updateTrails(pose_results);
    
    // 获取左右手腕轨迹
    auto left_trail = pose_controller_->getTrail("left", true);
    auto right_trail = pose_controller_->getTrail("right", true);
    
    // 合并轨迹到knife_trail
    knife_trail_.clear();
    for (const auto& p : left_trail) {
        if (p.x < game_width_) {
            knife_trail_.addPoint(p);
        }
    }
    for (const auto& p : right_trail) {
        if (p.x < game_width_) {
            knife_trail_.addPoint(p);
        }
    }
    
    // 检查碰撞
    for (auto& fruit : fruits_) {
        if (!fruit->isAlive() || fruit->isCut()) continue;
        
        if (knife_trail_.checkCut(fruit.get())) {
            fruit->setCut(true);
            
            if (fruit->isBoom()) {
                // 炸弹：扣除生命值
                if (!zen_mode_) {
                    lives_ -= 1;
                    if (lives_ <= 0) {
                        state_ = GAME_OVER;
                    }
                }
                if (boom_sound_) {
                    Mix_PlayChannel(-1, boom_sound_, 0);
                }
                explosion_.trigger((int)fruit->getX(), (int)fruit->getY());
            } else {
                // 水果：增加分数
                score_ += 10;
                combo_count_++;
                if (cut_sound_) {
                    Mix_PlayChannel(-1, cut_sound_, 0);
                }
                flash_time_ = SDL_GetTicks();
                flash_x_ = (int)fruit->getX();
                flash_y_ = (int)fruit->getY();
            }
        }
    }
}

void FruitGame::drawUI() {
    // 绘制分数图标
    if (score_icon_) {
        SDL_Rect score_rect = {10, 10, 100, 40};
        SDL_RenderCopy(renderer_, score_icon_, nullptr, &score_rect);
    }
    
    // 绘制分数文字（简化：使用矩形代替文字）
    // 实际应该使用SDL_ttf渲染文字
    SDL_SetRenderDrawColor(renderer_, 255, 255, 255, 255);
    // 这里简化处理，实际应该渲染文字
    
    // 绘制生命值
    for (int i = 0; i < max_lives_ && i < 3; i++) {
        SDL_Texture* icon = (i < lives_) ? life_imgs_[i] : life_lost_imgs_[i];
        if (icon) {
            SDL_Rect life_rect = {
                game_width_ - 110 + i * 35,
                10,
                30,
                30
            };
            SDL_RenderCopy(renderer_, icon, nullptr, &life_rect);
        }
    }
}

void FruitGame::update() {
    if (state_ == START_SCENE) {
        playStartScene();
        return;
    }
    
    if (state_ == GAME_OVER) {
        showGameOver();
        return;
    }
    
    if (state_ != PLAYING) {
        return;
    }
    
    // 生成水果
    spawn_timer_++;
    if (spawn_timer_ > 20) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> count_dist(2, 4);
        spawnFruit(count_dist(gen));
        spawn_timer_ = 0;
    }
    
    // 更新水果
    updateFruits();
    
    // 检查碰撞
    checkCollisions();
    
    // 更新爆炸动画
    explosion_.update();
}

void FruitGame::draw() {
    if (state_ == START_SCENE || state_ == GAME_OVER) {
        return; // 这些状态有自己的绘制逻辑
    }
    
    // 绘制背景
    if (background_) {
        SDL_Rect bg_rect = {0, 0, game_width_, game_height_};
        SDL_RenderCopy(renderer_, background_, nullptr, &bg_rect);
    } else {
        SDL_SetRenderDrawColor(renderer_, 0, 0, 0, 255);
        SDL_Rect bg_rect = {0, 0, game_width_, game_height_};
        SDL_RenderFillRect(renderer_, &bg_rect);
    }
    
    // 绘制水果
    for (auto& fruit : fruits_) {
        fruit->draw(renderer_);
    }
    
    // 绘制刀痕轨迹
    knife_trail_.draw(renderer_);
    
    // 绘制爆炸动画
    explosion_.draw(renderer_);
    
    // 绘制闪光效果
    if (SDL_GetTicks() - flash_time_ < 100 && flash_) {
        int flash_w, flash_h;
        SDL_QueryTexture(flash_, nullptr, nullptr, &flash_w, &flash_h);
        SDL_Rect flash_rect = {
            flash_x_ - flash_w / 2,
            flash_y_ - flash_h / 2,
            flash_w,
            flash_h
        };
        SDL_RenderCopy(renderer_, flash_, nullptr, &flash_rect);
    }
    
    // 绘制UI
    drawUI();
}

void FruitGame::handleEvents(const SDL_Event& event) {
    if (event.type == SDL_QUIT) {
        should_quit_ = true;
    }
}

