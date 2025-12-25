#ifndef EXPLOSION_H
#define EXPLOSION_H

#include <vector>
#include <SDL2/SDL.h>

class Explosion {
public:
    Explosion();
    ~Explosion();
    
    // 设置动画帧
    void setFrames(const std::vector<SDL_Texture*>& frames);
    
    // 触发爆炸
    void trigger(int x, int y);
    
    // 更新动画
    void update();
    
    // 绘制
    void draw(SDL_Renderer* renderer);
    
    // 是否激活
    bool isActive() const { return active_; }

private:
    std::vector<SDL_Texture*> frames_;
    int index_;
    bool active_;
    int x_, y_;
    Uint32 start_time_;
    static const int FRAME_DURATION = 50; // 每帧持续时间（毫秒）
};

#endif // EXPLOSION_H

