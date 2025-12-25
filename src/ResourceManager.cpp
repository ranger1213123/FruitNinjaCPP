#include "ResourceManager.h"
#include <iostream>
#include <vector>
#ifdef _WIN32
#include <filesystem>
namespace fs = std::filesystem;
#else
#include <experimental/filesystem>
namespace fs = std::experimental::filesystem;
#endif

ResourceManager& ResourceManager::getInstance() {
    static ResourceManager instance;
    return instance;
}

ResourceManager::~ResourceManager() {
    cleanup();
}

std::string ResourceManager::findResourcePath(const std::string& name) {
    // 尝试多个路径
    std::vector<std::string> paths = {
        resource_dir_ + "/" + name,
        "../" + resource_dir_ + "/" + name,
        "../../" + resource_dir_ + "/" + name,
        name
    };
    
    for (const auto& path : paths) {
        if (fs::exists(path)) {
            return path;
        }
    }
    
    return name; // 返回原始路径
}

SDL_Texture* ResourceManager::loadImage(const std::string& path, SDL_Renderer* renderer, int width, int height) {
    // 检查缓存
    auto it = textures_.find(path);
    if (it != textures_.end()) {
        return it->second;
    }
    
    std::string full_path = findResourcePath(path);
    SDL_Surface* surface = IMG_Load(full_path.c_str());
    
    if (!surface) {
        std::cerr << "无法加载图片: " << full_path << " - " << IMG_GetError() << std::endl;
        return nullptr;
    }
    
    SDL_Texture* texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_FreeSurface(surface);
    
    if (!texture) {
        std::cerr << "无法创建纹理: " << SDL_GetError() << std::endl;
        return nullptr;
    }
    
    // 如果需要缩放
    if (width > 0 && height > 0) {
        // 注意: SDL2需要手动缩放,这里简化处理
        // 实际应该创建新的纹理并缩放
    }
    
    textures_[path] = texture;
    return texture;
}

Mix_Chunk* ResourceManager::loadSound(const std::string& path) {
    // 检查缓存
    auto it = sounds_.find(path);
    if (it != sounds_.end()) {
        return it->second;
    }
    
    std::string full_path = findResourcePath("sound/" + path);
    Mix_Chunk* chunk = Mix_LoadWAV(full_path.c_str());
    
    if (!chunk) {
        std::cerr << "无法加载音效: " << full_path << " - " << Mix_GetError() << std::endl;
        return nullptr;
    }
    
    sounds_[path] = chunk;
    return chunk;
}

void ResourceManager::cleanup() {
    for (auto& pair : textures_) {
        SDL_DestroyTexture(pair.second);
    }
    textures_.clear();
    
    for (auto& pair : sounds_) {
        Mix_FreeChunk(pair.second);
    }
    sounds_.clear();
}

