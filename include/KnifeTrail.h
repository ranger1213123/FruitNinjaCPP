#ifndef KNIFE_TRAIL_H
#define KNIFE_TRAIL_H

#include <vector>
#include <SDL2/SDL.h>

struct Point {
    int x, y;
    Point(int x = 0, int y = 0) : x(x), y(y) {}
};

class KnifeTrail {
public:
    KnifeTrail();
    
    void addPoint(const Point& pos);
    void draw(SDL_Renderer* renderer);
    bool checkCut(class Fruit* fruit);
    
    void clear() { points_.clear(); }
    const std::vector<Point>& getPoints() const { return points_; }

private:
    std::vector<Point> points_;
    static const int MAX_POINTS = 10;
    
    // 计算点到线段的距离
    double pointToSegmentDistance(int px, int py, int x1, int y1, int x2, int y2);
};

#endif // KNIFE_TRAIL_H

