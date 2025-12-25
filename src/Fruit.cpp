#include "Fruit.h"
#include "ResourceManager.h"
#include <random>
#include <cmath>

Fruit::Fruit(const std::string& img_name, SDL_Renderer* renderer) 
    : name_(img_name), x_(0), y_(0), vx_(0), vy_(0), gravity_(0.35f),
      alive_(true), cut_(false), peak_reached_(false), is_boom_(false),
      image_(nullptr), sliced_image_1_(nullptr), sliced_image_2_(nullptr) {
    
    // 检查是否是炸弹
    is_boom_ = (name_.find("boom") != std::string::npos);
    
    // 设置水果大小
    if (name_ == "watermelon") {
        width_ = 100; height_ = 100;
    } else if (name_ == "banana") {
        width_ = 90; height_ = 50;
    } else if (name_ == "pear") {
        width_ = 60; height_ = 60;
    } else if (name_ == "apple") {
        width_ = 70; height_ = 70;
    } else if (name_ == "basaha") {
        width_ = 60; height_ = 60;
    } else if (name_ == "sandia") {
        width_ = 110; height_ = 110;
    } else if (name_ == "peach") {
        width_ = 70; height_ = 70;
    } else {
        width_ = 60; height_ = 60;
    }
    
    // 加载图片
    ResourceManager& rm = ResourceManager::getInstance();
    std::string img_path = "fruit/" + name_ + ".png";
    image_ = rm.loadImage(img_path, renderer, width_, height_);
    
    if (!is_boom_) {
        sliced_image_1_ = rm.loadImage("fruit/" + name_ + "-1.png", renderer, width_, height_);
        sliced_image_2_ = rm.loadImage("fruit/" + name_ + "-2.png", renderer, width_, height_);
    }
    
    // 随机初始位置和速度
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> x_dist(100, 800 - 100);
    std::uniform_int_distribution<> y_dist(600 + 50, 600 + 150);
    std::uniform_real_distribution<float> vx_dist(-3.0f, 3.0f);
    std::uniform_real_distribution<float> vy_dist(-23.0f, -18.0f);
    
    x_ = x_dist(gen);
    y_ = y_dist(gen);
    vx_ = vx_dist(gen);
    vy_ = vy_dist(gen);
}

Fruit::~Fruit() {
    // SDL_Texture由ResourceManager管理,不需要手动释放
}

void Fruit::update() {
    if (!alive_) return;
    
    x_ += vx_;
    y_ += vy_;
    vy_ += gravity_;
    
    if (y_ > 600 + 50) {
        alive_ = false;
    }
    
    if (!peak_reached_ && vy_ >= 0 && y_ < 300) {
        peak_reached_ = true;
    }
}

void Fruit::draw(SDL_Renderer* renderer) {
    if (cut_ && sliced_image_1_ && sliced_image_2_) {
        int offset = 20;
        SDL_Rect dst1 = {(int)(x_ - offset), (int)y_, width_, height_};
        SDL_Rect dst2 = {(int)(x_ + offset), (int)y_, width_, height_};
        SDL_RenderCopy(renderer, sliced_image_1_, nullptr, &dst1);
        SDL_RenderCopy(renderer, sliced_image_2_, nullptr, &dst2);
    } else if (alive_ && image_) {
        SDL_Rect dst = {(int)x_, (int)y_, width_, height_};
        SDL_RenderCopy(renderer, image_, nullptr, &dst);
    }
}

bool Fruit::containsPoint(int px, int py) const {
    return (px >= x_ && px <= x_ + width_ && py >= y_ && py <= y_ + height_);
}

