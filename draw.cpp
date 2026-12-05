#include "draw.h"
#include <algorithm>
#include <cmath>
#include <cwchar>

void Draw::computeCombinedRanges(const std::vector<const Surface*>& surfaces, Point& outMin, Point& outMax)
{
    bool initialized = false;

    for (const Surface* surf : surfaces)
    {
        if (!surf || surf->getXCount() < 2 || surf->getYCount() < 2)
            continue;

        for (const Point& p : surf->getPoints())
        {
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z))
            {
                continue;
            }

            if (!initialized)
            {
                outMin = outMax = p;
                initialized = true;
            }
            else
            {
                outMin.x = std::min(outMin.x, p.x);
                outMin.y = std::min(outMin.y, p.y);
                outMin.z = std::min(outMin.z, p.z);

                outMax.x = std::max(outMax.x, p.x);
                outMax.y = std::max(outMax.y, p.y);
                outMax.z = std::max(outMax.z, p.z);
            }
        }
    }

    if (!initialized)
    {
        outMin = { -1.0, -1.0, -1.0 };
        outMax = { 1.0, 1.0, 1.0 };
        return;
    }

    if (outMin.z == outMax.z)
    {
        outMin.z -= 0.5;
        outMax.z += 0.5;
    }
}

void Draw::setupViewport(const Point& sharedMin, const Point& sharedMax, int windowWidth, int windowHeight, double zoom)
{
    width = windowWidth;
    height = windowHeight;
    minP = sharedMin;
    maxP = sharedMax;

    if (windowWidth <= 0 || windowHeight <= 0 ||
        !std::isfinite(zoom) || zoom <= 0)
    {
        scale = 0;
        return;
    }

    const double margin = 60;
    scale = std::min((width - 2 * margin) / 2.0, (height - 2 * margin) / 1.5) * zoom;
}

void Draw::drawAxes(HDC hdc, const Point& sharedMin, const Point& sharedMax, int windowWidth, int windowHeight, double zoom)
{
    setupViewport(sharedMin, sharedMax, windowWidth, windowHeight, zoom);
    if (scale <= 0)
        return;

    const int savedDC = SaveDC(hdc);
    SetBkMode(hdc, TRANSPARENT);
    SetTextAlign(hdc, TA_CENTER);

    Point origin = {
        std::clamp(0.0, minP.x, maxP.x),
        std::clamp(0.0, minP.y, maxP.y),
        std::clamp(0.0, minP.z, maxP.z)
    };

    double xSpan = maxP.x - minP.x;
    double ySpan = maxP.y - minP.y;
    double zSpan = maxP.z - minP.z;

    const double pad = 0.15;

    HPEN axisPen = CreatePen(PS_SOLID, 2, RGB(20, 20, 20));
    HPEN oldPen = (HPEN)SelectObject(hdc, axisPen);

    drawAxis(hdc,
        { minP.x - xSpan * pad, origin.y, origin.z },
        { maxP.x + xSpan * pad, origin.y, origin.z },
        minP.x, maxP.x, -22, -10, L"X");

    drawAxis(hdc,
        { origin.x, minP.y - ySpan * pad, origin.z },
        { origin.x, maxP.y + ySpan * pad, origin.z },
        minP.y, maxP.y, 0, 8, L"Y");

    drawAxis(hdc,
        { origin.x, origin.y, minP.z - zSpan * pad },
        { origin.x, origin.y, maxP.z + zSpan * pad },
        minP.z, maxP.z, -26, -10, L"Z");

    SelectObject(hdc, oldPen);
    DeleteObject(axisPen);
    if (savedDC != 0)
        RestoreDC(hdc, savedDC);
}

void Draw::drawSurface(HDC hdc, const Surface& surface, const Point& sharedMin, const Point& sharedMax,
    int windowWidth, int windowHeight, COLORREF color, double zoom)
{
    if (surface.getXCount() < 2 || surface.getYCount() < 2)
        return;

    setupViewport(sharedMin, sharedMax, windowWidth, windowHeight, zoom);
    if (scale <= 0)
        return;

    HPEN surfacePen = CreatePen(PS_SOLID, 1, color);
    HPEN oldPen = (HPEN)SelectObject(hdc, surfacePen);

    for (int i = 0; i < surface.getXCount(); i++)
    {
        for (int j = 0; j < surface.getYCount(); j++)
        {
            const Point& p = surface.getPoint(i, j);

            if (j + 1 < surface.getYCount())
                drawLine(hdc, p, surface.getPoint(i, j + 1));

            if (i + 1 < surface.getXCount())
                drawLine(hdc, p, surface.getPoint(i + 1, j));
        }
    }

    SelectObject(hdc, oldPen);
    DeleteObject(surfacePen);
}

POINT Draw::toScreen(const Point& p) const
{
    double xRange = maxP.x - minP.x;
    double yRange = maxP.y - minP.y;
    double zRange = maxP.z - minP.z;

    if (xRange == 0.0) xRange = 1.0;
    if (yRange == 0.0) yRange = 1.0;
    if (zRange == 0.0) zRange = 1.0;

    double x = (p.x - minP.x) / xRange - 0.5;
    double y = (p.y - minP.y) / yRange - 0.5;
    double z = (p.z - minP.z) / zRange - 0.5;

    double sx = y - x;
    double sy = z - 0.5 * x;

    POINT result;
    result.x = (LONG)(width / 2.0 + sx * scale);
    result.y = (LONG)(height / 2.0 - sy * scale);
    return result;
}

void Draw::drawLine(HDC hdc, const Point& a, const Point& b) const
{
    if (!std::isfinite(a.x) || !std::isfinite(a.y) || !std::isfinite(a.z) || !std::isfinite(b.x) || !std::isfinite(b.y) || !std::isfinite(b.z))
    {
        return;
    }

    POINT start = toScreen(a);
    POINT end = toScreen(b);

    MoveToEx(hdc, start.x, start.y, nullptr);
    LineTo(hdc, end.x, end.y);
}

void Draw::drawArrow(HDC hdc, const Point& start, const Point& end) const
{
    POINT a = toScreen(start);
    POINT b = toScreen(end);

    double dx = b.x - a.x;
    double dy = b.y - a.y;

    double length = std::sqrt(dx * dx + dy * dy);

    if (length < 1)
        return;

    double ux = dx / length;
    double uy = dy / length;

    const double arrowLength = 11;
    const double arrowWidth = 4;

    double baseX = b.x - ux * arrowLength;
    double baseY = b.y - uy * arrowLength;

    POINT left = {
        static_cast<LONG>(baseX - uy * arrowWidth),
        static_cast<LONG>(baseY + ux * arrowWidth)
    };

    POINT right = {
        static_cast<LONG>(baseX + uy * arrowWidth),
        static_cast<LONG>(baseY - ux * arrowWidth)
    };

    MoveToEx(hdc, b.x, b.y, nullptr);
    LineTo(hdc, left.x, left.y);

    MoveToEx(hdc, b.x, b.y, nullptr);
    LineTo(hdc, right.x, right.y);
}

void Draw::drawAxis(HDC hdc, const Point& start, const Point& end,
    double from, double to, int offsetX, int offsetY, const wchar_t* name) const
{
    drawLine(hdc, start, end);
    drawArrow(hdc, start, end);

    auto pointAt = [&](double t)
        {
            return toScreen({ start.x + (end.x - start.x) * t,
                              start.y + (end.y - start.y) * t,
                              start.z + (end.z - start.z) * t });
        };

    const double pad = 0.15;
    const double totalSpan = 1.0 + 2.0 * pad;
    const int divisions = 4;

    SetBkMode(hdc, OPAQUE);
    SetBkColor(hdc, RGB(255, 255, 255));
    SetTextColor(hdc, RGB(15, 15, 15));

    for (int i = 0; i <= divisions; i++)
    {
        double frac = (double)i / divisions;
        double value = from + (to - from) * frac;

        if (std::abs(value) < 1e-6 && wcscmp(name, L"Z") != 0)
            continue;

        double tAxis = (pad + frac) / totalSpan;
        POINT p = pointAt(tAxis);

        MoveToEx(hdc, p.x, p.y - 3, nullptr);
        LineTo(hdc, p.x, p.y + 4);

        wchar_t text[32];
        swprintf_s(text, L"%.2f", value);

        TextOutW(hdc, p.x + offsetX, p.y + offsetY, text, (int)wcslen(text));
    }

    SetBkMode(hdc, TRANSPARENT);
    POINT endLabel = pointAt(1.04);
    TextOutW(hdc, endLabel.x + offsetX, endLabel.y + offsetY, name, 1);
}