#pragma once
#include <windows.h>
#include <vector>
#include "surface.h"

class Draw
{
public:
    static void computeCombinedRanges(const std::vector<const Surface*>& surfaces, Point& outMin, Point& outMax);

    void drawAxes(
        HDC hdc,
        const Point& sharedMin,
        const Point& sharedMax,
        int windowWidth,
        int windowHeight,
        double zoom = 1.0);

    void drawSurface(
        HDC hdc,
        const Surface& surface,
        const Point& sharedMin,
        const Point& sharedMax,
        int windowWidth,
        int windowHeight,
        COLORREF color,
        double zoom = 1.0);

private:
    void setupViewport(const Point& sharedMin, const Point& sharedMax, int windowWidth, int windowHeight, double zoom);
    POINT toScreen(const Point& p) const;
    void drawLine(HDC hdc, const Point& a, const Point& b) const;
    void drawArrow(HDC hdc, const Point& start, const Point& end) const;
    void drawAxis(HDC hdc, const Point& start, const Point& end, double from, double to, int offsetX, int offsetY, const wchar_t* name) const;

    Point minP = {};
    Point maxP = {};
    int width = 0;
    int height = 0;
    double scale = 1.0;
};