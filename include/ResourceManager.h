#ifndef RESOURCE_MANAGER_H
#define RESOURCE_MANAGER_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_mixer.h>
#include <string>
#include <unordered_map>
#include <memory>

class ResourceManager {
public:
    static ResourceManager& getInstance();
    
    // 加载图片
    SDL_Texture* loadImage(const std::string& path, SDL_Renderer* renderer, int width = 0, int height = 0);
    
    // 加载音效
    Mix_Chunk* loadSound(const std::string& path);
    
    // 清理资源
    void cleanup();
    
    // 设置资源目录
    void setResourceDir(const std::string& dir) { resource_dir_ = dir; }

private:
    ResourceManager() = default;
    ~ResourceManager();
    ResourceManager(const ResourceManager&) = delete;
    ResourceManager& operator=(const ResourceManager&) = delete;
    
    std::unordered_map<std::string, SDL_Texture*> textures_;
    std::unordered_map<std::string, Mix_Chunk*> sounds_;
    std::string resource_dir_ = "resources";
    
    std::string findResourcePath(const std::string& name);
};

#endif // RESOURCE_MANAGER_H

