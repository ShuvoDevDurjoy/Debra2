#pragma once

#include <array>
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <utility>
#include <vector>
#include <utility>

#include <GraphEngine/Math/Var.hpp>
#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>

// A Manim-style graph y=f(x), with an overload for the engine's older
// three-dimensional callback signature.
class FunctionGraph : public GraphObject
{
public:
    using ScalarFunction = std::function<float(float)>;

    glm::vec3 (*func)(float, Var) = nullptr;
    ScalarFunction scalar_func;
    Var func_var;
    std::array<float, 3> range;
    std::vector<float> discontinuities;
    float discontinuity_epsilon = 1e-8f;

    GraphObject* getAreaUnderGraph(float x_start, float x_end,
                                   float baseline = 0.0f,
                                   GraphColor fill_color = GraphColor(0.0f, 0.0f, 1.0f),
                                   float fill_opacity = 0.5f) const;
    GraphObject* getAreaUnderGraph(
        GraphColor fill_color = GraphColor(0.0f, 0.0f, 1.0f),
        float fill_opacity = 0.5f,
        float baseline = 0.0f) const
    {
        return getAreaUnderGraph(range[0], range[1], baseline, fill_color, fill_opacity);
    }

    FunctionGraph(glm::vec3 (*f)(float, Var),
                  std::array<float, 3> range = {-8.0f, 8.0f, 0.25f},
                  Var v = Var(0), bool make_smooth = true)
        : func(f), func_var(v), range(range)
    {
        if (make_smooth)
            makeSmooth();
        Init();
    }

    explicit FunctionGraph(ScalarFunction f,
                           std::array<float, 3> x_range = {-8.0f, 8.0f, 0.25f},
                           bool make_smooth = true)
        : scalar_func(std::move(f)), range(x_range)
    {
        if (make_smooth)
            makeSmooth();
        Init();
    }

    void setDiscontinuities(const std::vector<float>& jumps, float epsilon = 1e-8f)
    {
        discontinuities = jumps;
        discontinuity_epsilon = std::max(0.0f, epsilon);
        if (is_initialized)
        {
            generatePoints();
            build_points_from_bezier();
            stroke_dirty = true;
            InitStrokeData();
        }
    }

    void generatePoints() override
    {
        points.clear();
        bezier_points.clear();
        bezier_sub_path_starts.clear();
        point_sub_path_ranges.clear();
        is_bezier_path = false;

        if ((!func && !scalar_func) || !std::isfinite(range[0]) || !std::isfinite(range[1]) ||
            !std::isfinite(range[2]) || range[2] == 0.0f)
            return;

        const float start = range[0];
        const float end = range[1];
        const float direction = end >= start ? 1.0f : -1.0f;
        const float step = std::abs(range[2]) * direction;
        float min_x = std::numeric_limits<float>::max();
        float max_x = std::numeric_limits<float>::lowest();
        float min_y = std::numeric_limits<float>::max();
        float max_y = std::numeric_limits<float>::lowest();
        float min_z = std::numeric_limits<float>::max();
        float max_z = std::numeric_limits<float>::lowest();
        auto point_at = [&](float t) {
            return scalar_func ? glm::vec3(t, scalar_func(t), 0.0f) : func(t, func_var);
        };

        std::vector<glm::vec3> path;
        auto flush_path = [&]() {
            if (path.empty()) return;
            start_bezier_path(path.front());
            for (size_t i = 1; i < path.size(); ++i)
                add_line_to(path[i]);
            path.clear();
        };

        std::vector<float> jumps;
        for (float jump : discontinuities)
            if (std::isfinite(jump) && jump > std::min(start, end) && jump < std::max(start, end))
                jumps.push_back(jump);
        std::sort(jumps.begin(), jumps.end());
        if (direction < 0.0f)
            std::reverse(jumps.begin(), jumps.end());

        std::vector<std::pair<float, float>> intervals;
        float cursor = start;
        for (float jump : jumps)
        {
            const float before = jump - direction * discontinuity_epsilon;
            const float after = jump + direction * discontinuity_epsilon;
            if (direction * (before - cursor) > 0.0f)
                intervals.push_back({cursor, before});
            cursor = after;
        }
        if (direction * (end - cursor) >= 0.0f)
            intervals.push_back({cursor, end});

        for (const auto& interval : intervals)
        {
            const float a = interval.first;
            const float b = interval.second;
            const size_t sample_count = static_cast<size_t>(std::ceil(std::abs(b - a) / std::abs(step))) + 1;
            path.clear();
            for (size_t i = 0; i < sample_count; ++i)
            {
                const float t = (i + 1 == sample_count) ? b : a + static_cast<float>(i) * step;
                const glm::vec3 point = point_at(t);
                if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))
                {
                    flush_path();
                    continue;
                }

                path.push_back(point);
                min_x = std::min(min_x, point.x);
                max_x = std::max(max_x, point.x);
                min_y = std::min(min_y, point.y);
                max_y = std::max(max_y, point.y);
                min_z = std::min(min_z, point.z);
                max_z = std::max(max_z, point.z);
            }
            flush_path();
        }

        if (!bezier_points.empty())
            setDimension(min_x, max_x, min_y, max_y, min_z, max_z);
    }
};

class FunctionGraphArea : public GraphObject
{
    std::vector<glm::vec3> contour;

public:
    FunctionGraphArea(std::vector<glm::vec3> curve_points,
                      float baseline,
                      GraphColor fill_color,
                      float fill_opacity)
        : contour(std::move(curve_points))
    {
        if (contour.empty()) return;
        const float z = contour.front().z;
        contour.emplace_back(contour.back().x, baseline, z);
        contour.emplace_back(contour.front().x, baseline, z);
        fill_colors = {fill_color};
        fillOpacity = fill_opacity;
        showFill = true;
        showStroke = false;
        Init();
    }

    void generatePoints() override
    {
        points.clear();
        if (contour.size() < 3) return;
        for (size_t i = 0; i < contour.size(); ++i)
        {
            const glm::vec3& start = contour[i];
            const glm::vec3& end = contour[(i + 1) % contour.size()];
            points.push_back(start);
            points.push_back(0.5f * (start + end));
            points.push_back(end);
        }
        points_are_quadratic_segments = true;
        is_bezier_path = false;
    }
};

inline GraphObject* FunctionGraph::getAreaUnderGraph(float x_start, float x_end,
                                                      float baseline,
                                                      GraphColor fill_color,
                                                      float fill_opacity) const
{
    if ((!func && !scalar_func) || !std::isfinite(x_start) || !std::isfinite(x_end) ||
        !std::isfinite(baseline) || x_start == x_end || range[2] == 0.0f)
        return nullptr;

    const float lower = std::min(range[0], range[1]);
    const float upper = std::max(range[0], range[1]);
    const float first = std::clamp(x_start, lower, upper);
    const float last = std::clamp(x_end, lower, upper);
    if (first == last) return nullptr;

    const float interval_min = std::min(first, last);
    const float interval_max = std::max(first, last);
    for (float jump : discontinuities)
        if (jump > interval_min && jump < interval_max)
            return nullptr;

    const float direction = last > first ? 1.0f : -1.0f;
    const float step = std::abs(range[2]);
    std::vector<glm::vec3> curve_points;
    auto evaluate = [&](float x) {
        return scalar_func ? glm::vec3(x, scalar_func(x), 0.0f) : func(x, func_var);
    };
    curve_points.push_back(evaluate(first));
    for (float x = first + direction * step;
         direction * (last - x) > 1e-6f;
         x += direction * step)
    {
        curve_points.push_back(evaluate(x));
    }
    curve_points.push_back(evaluate(last));
    for (const glm::vec3& point : curve_points)
        if (!std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))
            return nullptr;

    return new FunctionGraphArea(std::move(curve_points), baseline, fill_color, fill_opacity);
}
