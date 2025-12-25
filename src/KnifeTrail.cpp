#include "KnifeTrail.h"
#include "Fruit.h"
#include <algorithm>
#include <cmath>

KnifeTrail::KnifeTrail() {
    points_.reserve(MAX_POINTS);
}

void KnifeTrail::addPoint(const Point& pos) {
    if (!points_.empty()) {
        const Point& last = points_.back();
        // 平滑处理
        int smooth_x = (int)(last.x * 0.7 + pos.x * 0.3);
        int smooth_y = (int)(last.y * 0.7 + pos.y * 0.3);
        points_.push_back(Point(smooth_x, smooth_y));
    } else {
        points_.push_back(pos);
    }
    
    if (points_.size() > MAX_POINTS) {
        points_.erase(points_.begin());
    }
}

void KnifeTrail::draw(SDL_Renderer* renderer) {
    // 只绘制主游戏区内的轨迹
    std::vector<Point> filtered_points;
    for (const auto& p : points_) {
        if (p.x < 800) {  // GAME_WIDTH
            filtered_points.push_back(p);
        }
    }
    
    if (filtered_points.size() > 1) {
        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        for (size_t i = 1; i < filtered_points.size(); i++) {
            SDL_RenderDrawLine(renderer, 
                filtered_points[i-1].x, filtered_points[i-1].y,
                filtered_points[i].x, filtered_points[i].y);
        }
    }
}

bool KnifeTrail::checkCut(Fruit* fruit) {
    if (!fruit || !fruit->isAlive() || fruit->isCut()) {
        return false;
    }
    
    float fx = fruit->getX() + 30;
    float fy = fruit->getY() + 30;
    
    for (size_t i = 1; i < points_.size(); i++) {
        double dist = pointToSegmentDistance(
            (int)fx, (int)fy,
            points_[i-1].x, points_[i-1].y,
            points_[i].x, points_[i].y
        );
        
        if (dist < 40.0) {
            fruit->setCut(true);
            return true;
        }
    }
    
    return false;
}

double KnifeTrail::pointToSegmentDistance(int px, int py, int x1, int y1, int x2, int y2) {
    int A = px - x1;
    int B = py - y1;
    int C = x2 - x1;
    int D = y2 - y1;
    
    int dot = A * C + B * D;
    int len_sq = C * C + D * D;
    
    double param = (len_sq != 0) ? (double)dot / len_sq : -1.0;
    
    int xx, yy;
    if (param < 0) {
        xx = x1;
        yy = y1;
    } else if (param > 1) {
        xx = x2;
        yy = y2;
    } else {
        xx = x1 + (int)(param * C);
        yy = y1 + (int)(param * D);
    }
    
    int dx = px - xx;
    int dy = py - yy;
    return std::sqrt(dx * dx + dy * dy);
}

