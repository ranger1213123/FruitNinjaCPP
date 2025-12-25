#ifndef GAME_H
#define GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <string>
#include <memory>
#include <opencv2/opencv.hpp>
#include "Fruit.h"
#include "KnifeTrail.h"
#include "PoseController.h"
#include "MainMenu.h"
#include "FruitGame.h"
#include "Explosion.h"

class Game {
public:
    Game();
    ~Game();
    
    bool initialize();
    void run();
    void cleanup();

private:
    SDL_Window* window_;
    SDL_Renderer* renderer_;
    SDL_Event event_;
    bool running_;
    
    std::unique_ptr<MainMenu> main_menu_;
    std::unique_ptr<FruitGame> game_;
    std::unique_ptr<PoseController> pose_controller_;
    
    int window_width_;
    int window_height_;
    static const int GAME_WIDTH = 800;
    static const int GAME_HEIGHT = 600;
    
    enum GameMode {
        MENU,
        PLAYING_NORMAL,
        PLAYING_ZEN
    };
    GameMode current_mode_;
    
    // 辅助绘制函数
    void drawCameraFrame(const cv::Mat& frame_rgb);
    void drawTrail(const std::vector<Point>& trail, Uint8 r, Uint8 g, Uint8 b);
    
    // 处理菜单动作
    void handleMenuAction(MainMenu::MenuAction action);
};

#endif // GAME_H

