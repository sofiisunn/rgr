#pragma once
#include <vector>
#include <string>

struct Point
{
    double x;
    double y;
    double z;
};

struct SurfaceRange
{
    double xMin;
    double xMax;
    double yMin;
    double yMax;
    double step;
};

class Surface
{
public:
    Surface(const std::string& formula);

    void calculatePoints(
        double xMin,
        double xMax,
        double yMin,
        double yMax,
        double step
    );

    const std::string& getFormula() const;
    const SurfaceRange& getRange() const;
    int getXCount() const;
    int getYCount() const;
    const std::vector<Point>& getPoints() const;
    const Point& getPoint(int i, int j) const;

private:
    std::string formula;
    std::vector<Point> points;

    int xCount = 0;
    int yCount = 0;

    SurfaceRange range = {};
};