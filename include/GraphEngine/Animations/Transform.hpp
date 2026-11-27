#ifndef __TRANSFORM_HPP__
#define __TRANSFORM_HPP__

#include <GraphEngine/Animations/Animation.hpp>

class Transform : public Animation {
    struct Part {
        GraphMathObject* source;
        GraphMathObject* destination;
        std::vector<glm::vec3> source_points;
        std::vector<glm::vec3> destination_points;
        std::vector<std::vector<glm::vec3>> source_contours;
        std::vector<std::vector<glm::vec3>> destination_contours;
        float source_fill_opacity;
        float destination_fill_opacity;
        float source_stroke_opacity;
        float destination_stroke_opacity;
        float source_line_width;
        float destination_line_width;
        glm::vec3 source_translate, destination_translate;
        glm::vec3 source_scale, destination_scale;
        glm::vec3 source_rotation, destination_rotation;
        std::vector<GraphColor> source_fill_colors, destination_fill_colors;
        std::vector<GraphColor> source_stroke_colors, destination_stroke_colors;
        std::vector<GraphColor> source_colors, destination_colors;
    };

    std::vector<Part> parts;
    bool initialized = false;
    float path_arc = 0.0f;
    glm::vec3 path_arc_axis = glm::vec3(0.0f, 0.0f, 1.0f);

    void alignAndCollect(GraphMathObject* source, GraphMathObject* destination);

public:
    Transform(GraphMathObject* object, GraphMathObject* target,
              float path_arc = 0.0f,
              glm::vec3 path_arc_axis = glm::vec3(0.0f, 0.0f, 1.0f));
    void play(float dt) override;
};

#endif
