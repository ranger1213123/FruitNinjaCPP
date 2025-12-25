#ifndef FRUIT_H
#define FRUIT_H

#include <string>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

class Fruit {
public:
    Fruit(const std::string& img_name, SDL_Renderer* renderer);
    ~Fruit();
    
    void update();
    void draw(SDL_Renderer* renderer);
    
    bool isAlive() const { return alive_; }
    bool isCut() const { return cut_; }
    void setCut(bool cut) { cut_ = cut; }
    
    float getX() const { return x_; }
    float getY() const { return y_; }
    bool isBoom() const { return is_boom_; }
    bool peakReached() const { return peak_reached_; }
    
    // 检查点是否在水果范围内
    bool containsPoint(int px, int py) const;

private:
    std::string name_;
    SDL_Texture* image_;
    SDL_Texture* sliced_image_1_;
    SDL_Texture* sliced_image_2_;
    float x_, y_;
    float vx_, vy_;
    float gravity_;
    bool alive_;
    bool cut_;
    bool peak_reached_;
    bool is_boom_;
    int width_, height_;
};

#endif // FRUIT_H

