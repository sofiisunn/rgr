#include "surface.h"
#include "expression_parser.h"
#include <stdexcept>
#include <cmath>

Surface::Surface(const std::string& formula)
    : formula(formula)
{
}

void Surface::calculatePoints(
    double xMin, double xMax, double yMin, double yMax, double step)
{
    if (!std::isfinite(xMin) || !std::isfinite(xMax) || !std::isfinite(yMin) || !std::isfinite(yMax) || !std::isfinite(step) || xMin >= xMax || yMin >= yMax || step <= 0)
        throw std::runtime_error("Мінімум має бути меншим за максимум, а крок більшим за нуль");

    range = { xMin, xMax, yMin, yMax, step };

    double xSteps = (xMax - xMin) / step;
    double ySteps = (yMax - yMin) / step;

    if (xSteps > 499 || ySteps > 499)
        throw std::runtime_error("Занадто малий крок сітки");

    xCount = static_cast<int>(xSteps + 1e-9) + 1;
    yCount = static_cast<int>(ySteps + 1e-9) + 1;

    ExpressionParser parser(formula);
    points.clear();

    for (int i = 0; i < xCount; i++)
    {
        for (int j = 0; j < yCount; j++)
        {
            double x = xMin + i * step;
            double y = yMin + j * step;

            points.push_back({ x, y, parser.calculate(x, y) });
        }
    }
}


const std::string& Surface::getFormula() const
{
    return formula;
}

const SurfaceRange& Surface::getRange() const
{
    return range;
}

int Surface::getXCount() const
{
    return xCount;
}

int Surface::getYCount() const
{
    return yCount;
}

const std::vector<Point>& Surface::getPoints() const
{
    return points;
}

const Point& Surface::getPoint(int i, int j) const
{
    return points[i * yCount + j];
}

