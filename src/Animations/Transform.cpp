#include <GraphEngine/Animations/Transform.hpp>
#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>
#include <GraphEngine/Graphs/GraphObjects/ThreeDObject.hpp>
#include <algorithm>
#include <cmath>

namespace {

float smoothProgress(float elapsed, float duration) {
    const float t = duration <= 0.0f ? 1.0f : std::clamp(elapsed / duration, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

std::vector<std::vector<glm::vec3>> graphContours(const GraphObject& graph) {
    if (!graph.fill_contours.empty()) return graph.fill_contours;

    std::vector<std::vector<glm::vec3>> contours;
    if (graph.points_are_quadratic_segments && graph.points.size() >= 3 && graph.points.size() % 3 == 0) {
        std::vector<glm::vec3> contour;
        auto finish = [&]() {
            if (contour.size() > 1) contours.push_back(contour);
            contour.clear();
        };
        for (size_t i = 0; i < graph.points.size(); i += 3) {
            const glm::vec3 start = graph.points[i];
            if (!contour.empty() && glm::distance(contour.back(), start) > 1e-5f)
                finish();
            if (contour.empty()) contour.push_back(start);
            const glm::vec3 control = graph.points[i + 1];
            const glm::vec3 end = graph.points[i + 2];
            for (int sample = 1; sample <= 8; ++sample) {
                const float t = sample / 8.0f;
                const float omt = 1.0f - t;
                contour.push_back(omt * omt * start + 2.0f * omt * t * control + t * t * end);
            }
        }
        finish();
        return contours;
    }

    if (graph.points.size() > 1)
        contours.push_back(graph.points);
    return contours;
}

std::vector<glm::vec3> resampleContour(const std::vector<glm::vec3>& points, size_t count, bool closed) {
    if (points.empty()) return std::vector<glm::vec3>(count, glm::vec3(0.0f));

    size_t source_count = points.size();
    if (closed && source_count > 1 && glm::distance(points.front(), points.back()) < 1e-5f)
        --source_count;
    if (source_count == 0) return std::vector<glm::vec3>(count, points.front());
    if (source_count == 1) return std::vector<glm::vec3>(count, points.front());

    std::vector<glm::vec3> result;
    result.reserve(count + (closed ? 1 : 0));
    const size_t intervals = closed ? count : count - 1;
    for (size_t i = 0; i < count; ++i) {
        const float position = static_cast<float>(i) * (closed ? source_count : source_count - 1) / intervals;
        const size_t left = static_cast<size_t>(position) % source_count;
        const size_t right = closed ? (left + 1) % source_count : std::min(left + 1, source_count - 1);
        result.push_back(glm::mix(points[left], points[right], position - std::floor(position)));
    }
    if (closed) result.push_back(result.front());
    return result;
}

std::vector<glm::vec3> pointsFromContours(const std::vector<std::vector<glm::vec3>>& contours) {
    std::vector<glm::vec3> points;
    for (const auto& contour : contours) {
        if (contour.size() < 2) continue;
        for (size_t i = 0; i + 1 < contour.size(); ++i) {
            const glm::vec3& a = contour[i];
            const glm::vec3& b = contour[i + 1];
            points.push_back(a);
            points.push_back(0.5f * (a + b));
            points.push_back(b);
        }
    }
    return points;
}

std::vector<GraphColor> mixColors(const std::vector<GraphColor>& a,
                                  const std::vector<GraphColor>& b,
                                  float alpha) {
    if (a.empty() || b.empty()) return alpha < 0.5f ? a : b;
    const size_t count = std::max(a.size(), b.size());
    auto sample = [](const std::vector<GraphColor>& colors, size_t i, size_t n) {
        if (colors.size() == 1 || n == 1) return colors.front();
        const float position = static_cast<float>(i) * (colors.size() - 1) / (n - 1);
        const size_t left = static_cast<size_t>(position);
        const size_t right = std::min(left + 1, colors.size() - 1);
        const float t = position - left;
        return GraphColor(glm::mix(colors[left].RED, colors[right].RED, t),
                          glm::mix(colors[left].GREEN, colors[right].GREEN, t),
                          glm::mix(colors[left].BLUE, colors[right].BLUE, t));
    };
    std::vector<GraphColor> result;
    result.reserve(count);
    for (size_t i = 0; i < count; ++i) {
        const GraphColor ca = sample(a, i, count);
        const GraphColor cb = sample(b, i, count);
        result.emplace_back(glm::mix(ca.RED, cb.RED, alpha),
                            glm::mix(ca.GREEN, cb.GREEN, alpha),
                            glm::mix(ca.BLUE, cb.BLUE, alpha));
    }
    return result;
}

glm::vec3 interpolateAlongPath(glm::vec3 start, glm::vec3 end, float alpha,
                               float arc, glm::vec3 axis) {
    if (std::abs(arc) < 1e-6f || glm::length(axis) < 1e-6f)
        return glm::mix(start, end, alpha);
    axis = glm::normalize(axis);
    const glm::vec3 delta = end - start;
    const glm::vec3 center = 0.5f * (start + end) +
        0.5f * std::tan(0.5f * arc) * glm::cross(axis, delta);
    const glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), alpha * arc, axis);
    return center + glm::vec3(rotation * glm::vec4(start - center, 0.0f));
}

} // namespace

Transform::Transform(GraphMathObject* object, GraphMathObject* target,
                     float path_arc, glm::vec3 path_arc_axis)
    : Animation(object, target), path_arc(path_arc), path_arc_axis(path_arc_axis)
{
    anim_timing_func = smoothProgress;
}

void Transform::alignAndCollect(GraphMathObject* source, GraphMathObject* destination)
{
    if (!source || !destination) return;

    if (auto* source_graph = dynamic_cast<GraphObject*>(source)) {
        if (auto* target_graph = dynamic_cast<GraphObject*>(destination)) {
            auto from_contours = graphContours(*source_graph);
            auto to_contours = graphContours(*target_graph);
            std::vector<glm::vec3> from_points;
            std::vector<glm::vec3> to_points;

            if (!from_contours.empty() || !to_contours.empty()) {
                const size_t contour_count = std::max(from_contours.size(), to_contours.size());
                std::vector<std::vector<glm::vec3>> aligned_from_contours;
                std::vector<std::vector<glm::vec3>> aligned_to_contours;
                for (size_t i = 0; i < contour_count; ++i) {
                    const bool has_from = i < from_contours.size();
                    const bool has_to = i < to_contours.size();
                    const auto& from = has_from ? from_contours[i] : to_contours[i];
                    const auto& to = has_to ? to_contours[i] : from_contours[i];
                    const bool closed = (from.size() > 2 && glm::distance(from.front(), from.back()) < 1e-5f) ||
                                        (to.size() > 2 && glm::distance(to.front(), to.back()) < 1e-5f);
                    const size_t from_size = from.size() - (closed && from.size() > 2 && glm::distance(from.front(), from.back()) < 1e-5f ? 1 : 0);
                    const size_t to_size = to.size() - (closed && to.size() > 2 && glm::distance(to.front(), to.back()) < 1e-5f ? 1 : 0);
                    const size_t sample_count = std::max<size_t>(3, std::max(from_size, to_size));
                    auto make_missing = [&](const std::vector<glm::vec3>& existing) {
                        const glm::vec3 center = existing.empty() ? glm::vec3(0.0f) : existing.front();
                        return std::vector<glm::vec3>(sample_count + (closed ? 1 : 0), center);
                    };
                    auto aligned_from = has_from ? resampleContour(from, sample_count, closed) : make_missing(to);
                    auto aligned_to = has_to ? resampleContour(to, sample_count, closed) : make_missing(from);
                    aligned_from_contours.push_back(std::move(aligned_from));
                    aligned_to_contours.push_back(std::move(aligned_to));
                }
                from_contours = std::move(aligned_from_contours);
                to_contours = std::move(aligned_to_contours);
                from_points = pointsFromContours(from_contours);
                to_points = pointsFromContours(to_contours);
                source_graph->fill_contours = from_contours;
                source_graph->points = from_points;
                source_graph->points_are_quadratic_segments = true;
                source_graph->point_sub_path_ranges.clear();
                source_graph->is_bezier_path = false;
                source_graph->bezier_points.clear();
                source_graph->bezier_sub_path_starts.clear();
                source_graph->bezier_dirty = false;
            } else {
                from_points = source->points;
                to_points = destination->points;
                size_t count = std::max(from_points.size(), to_points.size());
                count = std::max<size_t>(3, ((count + 2) / 3) * 3);
                auto resample = [count](const std::vector<glm::vec3>& points) {
                    std::vector<glm::vec3> result;
                    if (points.empty()) return std::vector<glm::vec3>(count, glm::vec3(0.0f));
                    result.reserve(count);
                    for (size_t i = 0; i < count; ++i) {
                        const float position = static_cast<float>(i) * (points.size() - 1) / (count - 1);
                        const size_t left = static_cast<size_t>(position);
                        const size_t right = std::min(left + 1, points.size() - 1);
                        result.push_back(glm::mix(points[left], points[right], position - left));
                    }
                    return result;
                };
                from_points = resample(from_points);
                to_points = resample(to_points);
                source_graph->points_are_quadratic_segments = true;
                source_graph->point_sub_path_ranges.clear();
                source_graph->fill_contours.clear();
                source_graph->is_bezier_path = false;
                source_graph->bezier_points.clear();
                source_graph->bezier_sub_path_starts.clear();
                source_graph->bezier_dirty = false;
            }

            if (from_points.size() == to_points.size() && !from_points.empty()) {
                source_graph->points = from_points;
                source_graph->stroke_dirty = true;
                source_graph->fill_dirty = true;
                parts.push_back({source, destination, std::move(from_points), std::move(to_points),
                                 std::move(from_contours), std::move(to_contours),
                                 source->fillOpacity, destination->fillOpacity,
                                 source->stroke_opacity, destination->stroke_opacity,
                                 source->line_width, destination->line_width,
                                 source->translate, destination->translate,
                                 source->scale_factor, destination->scale_factor,
                                 source->rotation_vec, destination->rotation_vec,
                                 source_graph->fill_colors, target_graph->fill_colors,
                                 source_graph->stroke_colors, target_graph->stroke_colors,
                                 source_graph->colors, target_graph->colors});
            }
        }
    } else if (auto* source_surface = dynamic_cast<ThreeDObject*>(source)) {
        if (dynamic_cast<ThreeDObject*>(destination) && source->points.size() == destination->points.size() && !source->points.empty()) {
            source_surface->resetInterpolationState();
            parts.push_back({source, destination, source->points, destination->points, {}, {},
                             source->fillOpacity, destination->fillOpacity,
                             source->stroke_opacity, destination->stroke_opacity,
                             source->line_width, destination->line_width,
                             source->translate, destination->translate,
                             source->scale_factor, destination->scale_factor,
                             source->rotation_vec, destination->rotation_vec,
                             source->fill_colors, destination->fill_colors,
                             source->stroke_colors, destination->stroke_colors, {}, {}});
        }
    }

    const size_t children = std::min(source->subGraphObjects.size(), destination->subGraphObjects.size());
    for (size_t i = 0; i < children; ++i)
        alignAndCollect(source->subGraphObjects[i], destination->subGraphObjects[i]);
}

void Transform::play(float dt)
{
    if (dt < start_time) return;

    if (!initialized) {
        if (!targetObject->is_initialized) targetObject->Init();
        if (morphObject && !morphObject->is_initialized) morphObject->Init();
        alignAndCollect(targetObject, morphObject);
        initialized = true;
    }

    const float alpha = duration <= 0.0f || dt >= end_time
        ? 1.0f
        : std::clamp(anim_timing_func(dt - start_time, duration), 0.0f, 1.0f);

    for (Part& part : parts) {
        if (auto* graph = dynamic_cast<GraphObject*>(part.source)) {
            if (!part.source_contours.empty()) {
                graph->fill_contours.clear();
                for (size_t path = 0; path < part.source_contours.size(); ++path) {
                    std::vector<glm::vec3> contour;
                    contour.reserve(part.source_contours[path].size());
                    for (size_t i = 0; i < part.source_contours[path].size(); ++i)
                        contour.push_back(interpolateAlongPath(part.source_contours[path][i],
                                                               part.destination_contours[path][i], alpha,
                                                               path_arc, path_arc_axis));
                    graph->fill_contours.push_back(std::move(contour));
                }
                graph->points = pointsFromContours(graph->fill_contours);
            } else {
                for (size_t i = 0; i < part.source_points.size(); ++i)
                    graph->points[i] = interpolateAlongPath(part.source_points[i], part.destination_points[i], alpha,
                                                            path_arc, path_arc_axis);
            }
            graph->updateDimensions();
            graph->stroke_dirty = true;
            graph->fill_dirty = true;
            graph->colors = mixColors(part.source_colors, part.destination_colors, alpha);
            graph->fill_colors = mixColors(part.source_fill_colors, part.destination_fill_colors, alpha);
            graph->stroke_colors = mixColors(part.source_stroke_colors, part.destination_stroke_colors, alpha);
            graph->GraphMathObject::setFillColors(graph->fill_colors);
            graph->GraphMathObject::setStrokeColors(graph->stroke_colors);
        } else {
            part.source->interpolate(part.destination, alpha);
        }

        part.source->fillOpacity = glm::mix(part.source_fill_opacity, part.destination_fill_opacity, alpha);
        part.source->stroke_opacity = glm::mix(part.source_stroke_opacity, part.destination_stroke_opacity, alpha);
        part.source->line_width = glm::mix(part.source_line_width, part.destination_line_width, alpha);
        part.source->translate = glm::mix(part.source_translate, part.destination_translate, alpha);
        part.source->setScale(glm::mix(part.source_scale, part.destination_scale, alpha));
        part.source->rotation_vec = glm::mix(part.source_rotation, part.destination_rotation, alpha);
        if (!dynamic_cast<GraphObject*>(part.source)) {
            part.source->fill_colors = mixColors(part.source_fill_colors, part.destination_fill_colors, alpha);
            part.source->stroke_colors = mixColors(part.source_stroke_colors, part.destination_stroke_colors, alpha);
        }
    }
}
