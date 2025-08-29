#include <iostream>
#include <vector>
#include <deque>
#include <map>
#include <set>
#include <numeric>
#include <cmath>

using Point2d = std::pair<double, double>;
using Road = std::pair<Point2d, Point2d>;

const double cSqMinDist = 0.000001;

inline bool pointsCoincide(const Point2d & p1, const Point2d & p2)
{
    return pow(p2.first - p1.first, 2.0) + pow(p2.second - p1.second, 2.0) < cSqMinDist;
}

inline double getSegmentLength(const Point2d & sBegin, const Point2d & sEnd)
{
    return sqrt(pow(sEnd.first - sBegin.first, 2.0) + pow(sEnd.second - sBegin.second, 2.0));
}

inline bool onSegmentCollinear(const Point2d & sBegin, const Point2d & sEnd, const Point2d & point)
{
    bool xCondition;
    if (sBegin.first < sEnd.first)
    {
        xCondition = sBegin.first <= point.first && point.first <= sEnd.first;
    }
    else
    {
        xCondition = sEnd.first <= point.first && point.first <= sBegin.first;
    }

    bool yCondition;
    if (sBegin.second < sEnd.second)
    {
        yCondition = sBegin.second <= point.second && point.second <= sEnd.second;
    }
    else
    {
        yCondition = sEnd.second <= point.second && point.second <= sBegin.second;
    }

    return xCondition && yCondition;
}

inline void getCanonicalCoeffsFromSegment(const Point2d & sBegin, const Point2d & sEnd, double & a, double & b, double & c)
{
    a = sEnd.second - sBegin.second;
    b = sBegin.first - sEnd.first;
    c = sBegin.first * (sBegin.second - sEnd.second) + sBegin.second * (sEnd.first - sBegin.first);
}

inline double getDistanceToSegment(const Point2d & sBegin, const Point2d & sEnd, const Point2d & point)
{
    double a, b, c;
    getCanonicalCoeffsFromSegment(sBegin, sEnd, a, b, c);
    return fabs(a * point.first + b * point.second + c) / sqrt(a * a + b * b);
}

Point2d getNearestPointOnSegmentLine(const Point2d & sBegin, const Point2d & sEnd, const Point2d & point)
{
    double a, b, c;
    getCanonicalCoeffsFromSegment(sBegin, sEnd, a, b, c);
    double denom = a * a + b * b;
    return {(b * (b * point.first - a * point.second) - a * c) / denom, (a * (-b * point.first + a * point.second) - b * c) / denom};
}

double calcMovingAverageSpeed(std::deque<double> & speedsWindow, size_t windowSize, double segmentLength, double dt)
{
    if (speedsWindow.size() == windowSize)
    {
        speedsWindow.pop_front();
    }
    speedsWindow.push_back(segmentLength / dt);

    double result = 0.0;
    return std::accumulate(speedsWindow.begin(), speedsWindow.end(), result) / speedsWindow.size();
}

Point2d snapPointToRoute(const std::vector<Point2d> & vertices, const Point2d & point)
{
    Point2d result;

    std::map<double, size_t> distancesToSegments;
    for (size_t i = 0; i < vertices.size() - 1; ++i)
    {
        distancesToSegments.emplace(getDistanceToSegment(vertices[i], vertices[i + 1], point), i);
    }

    size_t minDistanceIndex = distancesToSegments.begin()->second;
    Point2d nearestPoint = getNearestPointOnSegmentLine(vertices[minDistanceIndex], vertices[minDistanceIndex + 1], point);
    if (onSegmentCollinear(vertices[minDistanceIndex], vertices[minDistanceIndex + 1], nearestPoint))
    {
        result = nearestPoint;
    }
    else
    {
        double sBeginDistance = getSegmentLength(vertices[minDistanceIndex], nearestPoint);
        result = (sBeginDistance > getSegmentLength(vertices[minDistanceIndex + 1], nearestPoint)) ? vertices[minDistanceIndex + 1]
                : vertices[minDistanceIndex];
    }

    return result;
}

size_t getSegmentIndexOnRoute(const std::vector<Point2d> & vertices, const Point2d & point, bool & forward)
{
    size_t iCurr, iNext;
    Point2d nearestPoint;
    if (forward)
    {
        for (iCurr = 0; iCurr < vertices.size() - 1; ++iCurr)
        {
            iNext = iCurr + 1;
            nearestPoint = getNearestPointOnSegmentLine(vertices[iCurr], vertices[iNext], point);
            if (onSegmentCollinear(vertices[iCurr], vertices[iNext], nearestPoint) && pointsCoincide(point, nearestPoint))
            {
                if (pointsCoincide(nearestPoint, vertices[iNext]) && iNext != vertices.size() - 1)
                {
                    ++iCurr;
                }
                break;
            }
        }
    }
    else
    {
        for (iCurr = vertices.size() - 1; iCurr > 1; --iCurr)
        {
            iNext = iCurr - 1;
            nearestPoint = getNearestPointOnSegmentLine(vertices[iCurr], vertices[iNext], point);
            if (onSegmentCollinear(vertices[iCurr], vertices[iNext], nearestPoint) && pointsCoincide(point, nearestPoint))
            {
                if (pointsCoincide(nearestPoint, vertices[iNext]) && iNext != 0)
                {
                    --iCurr;
                }
                break;
            }
        }
    }

    return iCurr;
}

Point2d traverseRoute(const std::vector<Point2d> & vertices, size_t & iSegment, const Point2d & currPoint, double & distance,
                      bool & forward, bool & pointReached)
{
    Point2d result;

    double segmentLength;
    double segmentPart;
    if (forward)
    {
        if (iSegment < vertices.size() - 1)
        {
            segmentLength = getSegmentLength(currPoint, vertices[iSegment + 1]);
            if (distance > segmentLength)
            {
                ++iSegment;
                distance -= getSegmentLength(currPoint, vertices[iSegment]);
                if (iSegment < vertices.size() - 1)
                {
                    segmentLength = getSegmentLength(vertices[iSegment], vertices[iSegment + 1]);
                    while (distance > segmentLength)
                    {
                        distance -= segmentLength;
                        if (iSegment < vertices.size() - 1)
                        {
                            ++iSegment;
                            segmentLength = getSegmentLength(vertices[iSegment], vertices[iSegment + 1]);
                        }
                        else
                        {
                            result = vertices[vertices.size() - 1];
                            forward = !forward;
                            break;
                        }
                    }

                    if (distance < segmentLength)
                    {
                        segmentPart = distance / segmentLength;
                        result =
                        {
                            vertices[iSegment].first + segmentPart * (vertices[iSegment + 1].first - vertices[iSegment].first),
                            vertices[iSegment].second + segmentPart * (vertices[iSegment + 1].second - vertices[iSegment].second),
                        };
                        pointReached = true;
                    }
                }
                else
                {
                    result = vertices[vertices.size() - 1];
                    forward = !forward;
                }
            }
            else
            {
                segmentPart = 1.0 - (segmentLength - distance) / getSegmentLength(vertices[iSegment], vertices[iSegment + 1]);
                result =
                {
                    vertices[iSegment].first + segmentPart * (vertices[iSegment + 1].first - vertices[iSegment].first),
                    vertices[iSegment].second + segmentPart * (vertices[iSegment + 1].second - vertices[iSegment].second),
                };
                pointReached = true;
            }
        }
        else
        {
            result = vertices[vertices.size() - 1];
            forward = !forward;
        }
    }
    else
    {
        if (iSegment > 0)
        {
            segmentLength = getSegmentLength(currPoint, vertices[iSegment - 1]);
            if (distance > segmentLength)
            {
                --iSegment;
                distance -= getSegmentLength(currPoint, vertices[iSegment]);
                if (iSegment > 0)
                {
                    segmentLength = getSegmentLength(vertices[iSegment], vertices[iSegment - 1]);
                    while (distance > segmentLength)
                    {
                        distance -= segmentLength;
                        if (iSegment > 0)
                        {
                            --iSegment;
                            segmentLength = getSegmentLength(vertices[iSegment], vertices[iSegment - 1]);
                        }
                        else
                        {
                            result = vertices[0];
                            forward = !forward;
                            break;
                        }
                    }

                    if (distance < segmentLength)
                    {
                        segmentPart = distance / segmentLength;
                        result =
                        {
                            vertices[iSegment].first + segmentPart * (vertices[iSegment - 1].first - vertices[iSegment].first),
                            vertices[iSegment].second + segmentPart * (vertices[iSegment - 1].second - vertices[iSegment].second),
                        };
                        pointReached = true;
                    }
                }
                else
                {
                    result = vertices[0];
                    forward = !forward;
                }
            }
            else
            {
                segmentPart = 1.0 - (segmentLength - distance) / getSegmentLength(vertices[iSegment], vertices[iSegment - 1]);
                result =
                {
                    vertices[iSegment].first + segmentPart * (vertices[iSegment - 1].first - vertices[iSegment].first),
                    vertices[iSegment].second + segmentPart * (vertices[iSegment - 1].second - vertices[iSegment].second),
                };
                pointReached = true;
            }
        }
        else
        {
            result = vertices[0];
            forward = !forward;
        }
    }

    return result;
}

Point2d getNextRoutePoint(const std::vector<Point2d> & vertices, size_t iSegment, const Point2d & currPoint, double speed, double time,
                          bool & forward)
{
    Point2d result = currPoint;

    double distance = speed * time;
    bool pointReached = false;
    while (!pointReached)
    {
        result = traverseRoute(vertices, iSegment, result, distance, forward, pointReached);
    }

    return result;
}

Road getRoadByEnd(const std::set<Road>& roads, const Road & currRoad, const Point2d & roadEnd, bool & first)
{
    Road result = currRoad;
    bool success = false;
    for (auto & road : roads)
    {
        if (pointsCoincide(roadEnd, road.first) && road != currRoad)
        {
            success = true;
            result = road;
            first = true;
            break;
        }

        if (pointsCoincide(roadEnd, road.second) && road != currRoad)
        {
            success = true;
            result = road;
            first = false;
            break;
        }
    }

    if (!success)
    {
        first = pointsCoincide(roadEnd, result.first) ? true : false;
    }

    return result;
}

void advanceCurrPoint(const std::set<Road> & roads, Point2d & currPoint, Road & prevRoad, Road & currRoad, bool & toSecond,
                      double & distance)
{
    Point2d roadEnd = (toSecond) ? currRoad.second : currRoad.first;
    double roadRest = getSegmentLength(currPoint, roadEnd);

    distance -= roadRest;
    prevRoad = currRoad;
    currRoad = getRoadByEnd(roads, currRoad, roadEnd, toSecond);
    currPoint = (toSecond) ? currRoad.first : currRoad.second;
}

Point2d getForecastPoint(const std::set<Road> & roads, Point2d & currPoint, Road & prevRoad, Road & currRoad,
                         bool toSecond, double & distance, Road & forecastRoad)
{
    Point2d result;

    Point2d roadEnd = (toSecond) ? currRoad.second : currRoad.first;
    double roadRest = getSegmentLength(currPoint, roadEnd);

    while (distance >= roadRest)
    {
        advanceCurrPoint(roads, currPoint, prevRoad, currRoad, toSecond, distance);
        roadEnd = (toSecond) ? currRoad.second : currRoad.first;
        roadRest = getSegmentLength(currPoint, roadEnd);
    }

    forecastRoad = currRoad;
    double segmentPart = distance / roadRest;
    result =
    {
        currPoint.first + segmentPart * (roadEnd.first - currPoint.first),
        currPoint.second + segmentPart * (roadEnd.second - currPoint.second),
    };

    return result;
}

int main()
{
    std::map<std::string, std::pair<double, double>> testMap;
    testMap.emplace("hello", std::pair<double, double>{1.0, 2.5});
    for (auto & item : testMap)
    {
        std::cout << item.first << ", (" << item.second.first << ", " << item.second.second << ")\n";
    }

    std::vector<Point2d> vertices
    {
        {-6.0, 2.0},
        {-2.0, 5.0},
        {0.0, 0.0},
        {5.0, 2.0},
        {4.0, -3.0},
        {1.0, -4.0},
        {2.0, -2.0},
        {2.0, 3.0}
    };
//    {
//        {-5.0, 0.0},
//        {-5.0, 5.0},
//        {5.0, 5.0},
//        {5.0, 0.0}
//    };

    std::vector<std::pair<Point2d, double>> routeInSegments;
    auto vertexIt = vertices.begin();
    auto nextVertexIt = vertices.begin();
    for (; vertexIt != vertices.end(); ++vertexIt)
    {
        if (vertexIt != std::prev(vertices.end()))
        {
            nextVertexIt = std::next(vertexIt);
            routeInSegments.emplace_back(*vertexIt, getSegmentLength(*vertexIt, *nextVertexIt));
        }
        else
        {
            routeInSegments.emplace_back(*vertexIt, 0.0);
        }
    }

    for (auto & segment : routeInSegments)
    {
        std::cout << "Begin point (" << segment.first.first << ", " << segment.first.second << "), length " << segment.second << '\n';
    }

    std::vector<Point2d> coords
    {
        {-3.0, 4.25},
        {-1.0, 2.5},
        {0.0, 0.0},
        {4.0, 1.6},
        {4.6, 0.0},
        {3.0, -3.33},
        {2.0, -2.0},
        {2.0, 2.0}
    };

    bool forwardDirection = true;
    Point2d forecastPoint = getNextRoutePoint(vertices, 0, {-3.0, 4.25}, 30.0, 3.0, forwardDirection);

    double avgSpeed = 0.0;
    size_t speedsWindowSize = 5;
    std::deque<double> speedsWindow;
    double dt = 1.5;
    double totalDistance = 0.0;
    double partDistance;
    double totalTime = 0.0;
    size_t currIsegment = 0;
    size_t prevIsegment = 0;
    Point2d prevPoint = vertices[prevIsegment];
    Point2d currPoint;
    std::cout << '\n';
    for (auto coordsIt = coords.begin(); coordsIt != coords.end(); ++coordsIt)
    {
        partDistance = 0.0;
        currPoint = snapPointToRoute(vertices, *coordsIt);

        forwardDirection = !forwardDirection;
        currIsegment = getSegmentIndexOnRoute(vertices, currPoint, forwardDirection);
        std::cout << "Current segment backward " << currIsegment;
        forwardDirection = !forwardDirection;
        currIsegment = getSegmentIndexOnRoute(vertices, currPoint, forwardDirection);
        std::cout << ", forward " << currIsegment << '\n';

        if (prevIsegment < currIsegment)
        {
            for (size_t iSegment = prevIsegment + 1; iSegment < currIsegment + 1; ++iSegment)
            {
                partDistance += getSegmentLength(prevPoint, vertices[iSegment]);
            }
        }
        partDistance += getSegmentLength(vertices[currIsegment], currPoint);

        totalTime += dt;
        totalDistance += partDistance;
        avgSpeed = calcMovingAverageSpeed(speedsWindow, speedsWindowSize, partDistance, dt);
        forecastPoint = getNextRoutePoint(vertices, currIsegment, *coordsIt, avgSpeed, dt, forwardDirection);
        std::cout << "Current point (" << coordsIt->first << ", " << coordsIt->second << "), snapped to route point (" << currPoint.first
                  << ", " << currPoint.second << "), forecast point (" << forecastPoint.first << ", " << forecastPoint.second
                  << "), average speed " << avgSpeed << ", time delta " << dt << ", partial distance " << partDistance << ", elapsed time "
                  << totalTime << ", total distance " << totalDistance << '\n';

        prevPoint = currPoint;
        prevIsegment = currIsegment;
    }

    std::set<Road> roads =
    {
        {{0.0, 0.0}, {0.0, 1.0}},
        {{0.0, 1.0}, {1.0, 2.0}},
        {{1.0, 2.0}, {4.0, 2.0}},
        {{4.0, 2.0}, {6.0, 0.0}},
        {{6.0, 0.0}, {6.0, -1.0}},
        {{4.0, 2.0}, {4.0, 4.0}}
    };

    currPoint = {4.0, 3.0};
    Road currRoad = {{4.0, 2.0}, {4.0, 4.0}};
    Road prevRoad = currRoad;
    Road forecastRoad;
    bool toSecond = true;
    double distance = 3.0;
    forecastPoint = getForecastPoint(roads, currPoint, prevRoad, currRoad, toSecond, distance, forecastRoad);
    std::cout << '\n';
    std::cout << "Forecast point (" << forecastPoint.first << ", " << forecastPoint.second << "), forecast road (("
              << forecastRoad.first.first << ", " << forecastRoad.first.second << "), (" << forecastRoad.second.first << ", "
              << forecastRoad.second.second << "))\n";
    return 0;
}
