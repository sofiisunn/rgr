#include "scene.h"
#include <algorithm>
#include <utility>

void Scene::add(std::unique_ptr<Surface> surface, COLORREF color)
{
    if (!surface)
        return;

    items.push_back({ std::move(surface), color });
    resetView();
}

void Scene::clear()
{
    items.clear();
    resetView();
}

bool Scene::isEmpty() const
{
    return items.empty();
}

int Scene::count() const
{
    return static_cast<int>(items.size());
}

const Surface& Scene::surfaceAt(int index) const
{
    return *items[index].surface;
}

COLORREF Scene::colorAt(int index) const
{
    return items[index].color;
}

void Scene::zoomAt(bool closer, int mouseX, int mouseY, int width, int height)
{
    double newZoom = closer ? zoom * ZOOM_STEP : zoom / ZOOM_STEP;
    newZoom = std::clamp(newZoom, ZOOM_MIN, ZOOM_MAX);
    double ratio = newZoom / zoom;

    double dx = mouseX - width / 2.0;
    double dy = mouseY - height / 2.0;

    panX = dx - (dx - panX) * ratio;
    panY = dy - (dy - panY) * ratio;

    zoom = newZoom;
}

void Scene::resetView()
{
    zoom = 1.0;
    panX = 0.0;
    panY = 0.0;
}

void Scene::draw(HDC hdc, int width, int height)
{
    if (items.empty())
        return;

    POINT oldOrigin;
    SetViewportOrgEx(hdc, static_cast<int>(panX), static_cast<int>(panY), &oldOrigin);

    std::vector<const Surface*> list;
    for (const Item& item : items)
        list.push_back(item.surface.get());

    Point minP = {};
    Point maxP = {};
    Draw::computeCombinedRanges(list, minP, maxP);

    for (const Item& item : items)
        drawer.drawSurface(hdc, *item.surface, minP, maxP, width, height, item.color, zoom);

    drawer.drawAxes(hdc, minP, maxP, width, height, zoom);

    SetViewportOrgEx(hdc, oldOrigin.x, oldOrigin.y, nullptr);
}