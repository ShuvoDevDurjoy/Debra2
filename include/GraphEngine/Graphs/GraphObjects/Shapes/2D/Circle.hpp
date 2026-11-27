#ifndef __CIRCLE_HPP__
#define __CIRCLE_HPP__

#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>
#include <cmath>

class Circle : public GraphObject
{
public:
    float radius, centerX, centerY, centerZ;

    Circle(float radius, float x, float y, float z = 0.0f)
        : radius(std::abs(radius)), centerX(x), centerY(y), centerZ(z)
    {
        Init();
    }

    Circle(float radius = 5.0f, glm::vec3 pos = glm::vec3(0.0f))
        : Circle(radius, pos.x, pos.y, pos.z)
    {
    }

    glm::vec3 pointAtAngle(float angle) const
    {
        return glm::vec3(centerX + radius * std::cos(angle),
                         centerY + radius * std::sin(angle), centerZ);
    }

    float getRadius() const { return radius; }
    glm::vec3 getCenter() const { return glm::vec3(centerX, centerY, centerZ); }

    void generatePoints() override
    {
        points.clear();
        bezier_points.clear();
        bezier_sub_path_starts.clear();
        point_sub_path_ranges.clear();
        quadratic_segment_ranges.clear();
        is_bezier_path = false;
        points_are_quadratic_segments = false;

        constexpr int component_count = 16;
        const float step = 2.0f * static_cast<float>(M_PI) / component_count;
        const float handle_radius = radius / std::cos(step * 0.5f);
        const glm::vec3 c(centerX, centerY, centerZ);
        for (int i = 0; i < component_count; ++i)
        {
            const float angle0 = i * step;
            const float angle1 = (i + 1) * step;
            const float handle_angle = 0.5f * (angle0 + angle1);
            const glm::vec3 start = c + radius * glm::vec3(std::cos(angle0), std::sin(angle0), 0.0f);
            const glm::vec3 handle = c + handle_radius * glm::vec3(std::cos(handle_angle), std::sin(handle_angle), 0.0f);
            const glm::vec3 end = i + 1 == component_count
                ? c + glm::vec3(radius, 0.0f, 0.0f)
                : c + radius * glm::vec3(std::cos(angle1), std::sin(angle1), 0.0f);
            add_quadratic(start, handle, end);
        }

        setDimension(centerX - radius, centerX + radius,
                     centerY - radius, centerY + radius,
                     centerZ, centerZ);
    }
};

class Dot : public Circle
{
public:
    Dot(float r = 4.0f, float centerX = 0.0f, float centerY = 0.0f, float centerZ = 0.0f)
        : Circle(r, centerX, centerY, centerZ)
    {
        showStroke = false;
        showFill = true;
    }
};

#endif
