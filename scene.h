#pragma once
#include <memory>
#include <vector>
#include "draw.h"
#include "surface.h"

class Scene
{
public:
    void add(std::unique_ptr<Surface> surface, COLORREF color);
    void clear();
    bool isEmpty() const;

    int count() const;
    const Surface& surfaceAt(int index) const;
    COLORREF colorAt(int index) const;

    void zoomAt(bool closer, int mouseX, int mouseY, int width, int height);

    void draw(HDC hdc, int width, int height);

private:
    struct Item
    {
        std::unique_ptr<Surface> surface;
        COLORREF color;
    };

    static constexpr double ZOOM_STEP = 1.15;
    static constexpr double ZOOM_MIN = 0.2;
    static constexpr double ZOOM_MAX = 5.0;

    std::vector<Item> items;
    Draw drawer;
    double zoom = 1.0;

    void resetView();

    double panX = 0.0;
    double panY = 0.0;
};
