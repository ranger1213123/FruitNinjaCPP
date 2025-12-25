#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <SDL2/SDL.h>
#include <vector>
#include <string>
#include <memory>

struct Point;

class MainMenu {
public:
    enum MenuAction {
        NONE,
        NORMAL_GAME,
        ZEN_MODE,
        QUIT
    };
    
    MainMenu(SDL_Renderer* renderer, int game_width, int game_height);
    ~MainMenu();
    
    // 更新动画
    void update();
    
    // 绘制菜单
    void draw();
    
    // 检查姿态选择（通过手腕位置）
    MenuAction checkPoseSelect(const Point& left_wrist, const Point& right_wrist);
    
    // 检查鼠标点击
    MenuAction checkMouseClick(int x, int y);

private:
    SDL_Renderer* renderer_;
    int game_width_;
    int game_height_;
    
    SDL_Texture* background_;
    SDL_Texture* logo_;
    SDL_Texture* ninja_;
    
    struct Button {
        SDL_Texture* base_image_;
        SDL_Texture* fruit_image_;
        int center_x_, center_y_;
        MenuAction action_;
        float angle_;
        int hover_frames_;
        
        Button() : base_image_(nullptr), fruit_image_(nullptr), 
                   center_x_(0), center_y_(0), action_(NONE), 
                   angle_(0.0f), hover_frames_(0) {}
    };
    
    std::vector<Button> buttons_;
    
    float anim_time_;
    float ninja_y_;
    float logo_y_;
    float target_y_ninja_;
    float target_y_logo_;
    Uint8 mask_alpha_;
    
    static const int HOVER_THRESHOLD = 120; // 2秒，60fps
    
    // 辅助函数
    float bounceIn(float t, float target);
    bool checkButtonHover(const Button& btn, int x, int y);
};

#endif // MAIN_MENU_H

