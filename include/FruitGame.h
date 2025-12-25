#ifndef FRUIT_GAME_H
#define FRUIT_GAME_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>
#include <vector>
#include <memory>
#include <string>
#include "Fruit.h"
#include "KnifeTrail.h"
#include "Explosion.h"
#include "PoseController.h"

class FruitGame {
public:
    enum GameState {
        START_SCENE,
        PLAYING,
        GAME_OVER
    };
    
    FruitGame(SDL_Renderer* renderer, PoseController* pose_controller, 
              int game_width, int game_height, bool zen_mode = false);
    ~FruitGame();
    
    // 更新游戏逻辑
    void update();
    
    // 绘制游戏
    void draw();
    
    // 处理事件
    void handleEvents(const SDL_Event& event);
    
    // 获取游戏状态
    GameState getState() const { return state_; }
    
    // 是否应该退出
    bool shouldQuit() const { return should_quit_; }
    
    // 重置游戏
    void reset();

private:
    SDL_Renderer* renderer_;
    PoseController* pose_controller_;
    int game_width_;
    int game_height_;
    bool zen_mode_;
    
    GameState state_;
    bool should_quit_;
    
    // 资源
    SDL_Texture* background_;
    SDL_Texture* flash_;
    SDL_Texture* score_icon_;
    std::vector<SDL_Texture*> life_imgs_;
    std::vector<SDL_Texture*> life_lost_imgs_;
    
    // 音效
    Mix_Chunk* throw_sound_;
    Mix_Chunk* cut_sound_;
    Mix_Chunk* boom_sound_;
    Mix_Chunk* start_sound_;
    
    // 游戏对象
    std::vector<std::unique_ptr<Fruit>> fruits_;
    KnifeTrail knife_trail_;
    Explosion explosion_;
    
    // 游戏状态
    int score_;
    int lives_;
    int max_lives_;
    int spawn_timer_;
    int combo_count_;
    
    // 视觉效果
    Uint32 flash_time_;
    int flash_x_, flash_y_;
    
    // 水果名称列表
    std::vector<std::string> fruit_names_;
    
    // 辅助函数
    void spawnFruit(int count = 1);
    void playStartScene();
    void showGameOver();
    void updateFruits();
    void checkCollisions();
    void drawUI();
};

#endif // FRUIT_GAME_H

