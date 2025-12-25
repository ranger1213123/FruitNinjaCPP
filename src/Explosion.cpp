#include "Explosion.h"
#include <algorithm>

Explosion::Explosion() 
    : index_(0), active_(false), x_(0), y_(0), start_time_(0) {
}

Explosion::~Explosion() {
    // SDL_Texture由ResourceManager管理，不需要手动释放
}

void Explosion::setFrames(const std::vector<SDL_Texture*>& frames) {
    frames_ = frames;
}

void Explosion::trigger(int x, int y) {
    active_ = true;
    index_ = 0;
    x_ = x;
    y_ = y;
    start_time_ = SDL_GetTicks();
}

void Explosion::update() {
    if (!active_ || frames_.empty()) return;
    
    Uint32 now = SDL_GetTicks();
    if (now - start_time_ > FRAME_DURATION) {
        index_++;
        start_time_ = now;
        
        if (index_ >= (int)frames_.size()) {
            active_ = false;
            index_ = 0;
        }
    }
}

void Explosion::draw(SDL_Renderer* renderer) {
    if (!active_ || frames_.empty() || index_ >= (int)frames_.size()) {
        return;
    }
    
    SDL_Texture* frame = frames_[index_];
    if (!frame) return;
    
    int width, height;
    SDL_QueryTexture(frame, nullptr, nullptr, &width, &height);
    
    SDL_Rect dst_rect = {
        x_ - width / 2,
        y_ - height / 2,
        width,
        height
    };
    
    SDL_RenderCopy(renderer, frame, nullptr, &dst_rect);
}

