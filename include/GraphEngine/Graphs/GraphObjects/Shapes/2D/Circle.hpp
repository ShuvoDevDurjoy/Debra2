#ifndef __CIRCLE_HPP__
#define __CIRCLE_HPP__

#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>

class Circle : public GraphObject
{
    public:
        float radius, centerX, centerY, centerZ;

    public:
        Circle(float radius, float x, float y, float z = 0.0f)
        {
            this->radius = radius;
            this->centerX = x;
            this->centerY = y;
            this->centerZ = z;
            makeSmooth();
            Init();
        }

        Circle(float radius = 5, glm::vec3 pos = glm::vec3(0.0f))
        { // 0 sides so BasePolygon generates nothing
            // Increase subdivision for smoother circle
            this->radius = radius;
            this->centerX = pos.x;
            this->centerY = pos.y;
            this->centerZ = pos.z;
            // bezier_subdivision_resolution = 128;
            makeSmooth();
            Init();
        }

        void generatePoints() override
        {
            glm::vec3 c = glm::vec3(centerX, centerY, centerZ);
            const int segment_count = 16;
            const float angle_step = glm::two_pi<float>() / segment_count;

            glm::vec3 first = c + glm::vec3(radius, 0, 0);
            start_bezier_path(first);

            for (int i = 0; i < segment_count; ++i)
            {
                float a0 = i * angle_step;
                float a1 = (i + 1) * angle_step;
                float am = (a0 + a1) * 0.5f;

                glm::vec3 control = c + glm::vec3(
                                             radius * std::cos(am) / std::cos(angle_step * 0.5f),
                                             radius * std::sin(am) / std::cos(angle_step * 0.5f),
                                             0);

                glm::vec3 end = (i == segment_count - 1)
                                    ? first
                                    : c + glm::vec3(radius * std::cos(a1), radius * std::sin(a1), 0);
                add_quadratic_bezier_curve_to(control, end);
            }

            setDimension(centerX - radius, centerX + radius, centerY - radius, centerY + radius);
        }
};

class Dot: public Circle{
    public: 
        Dot(float r = 4.0f, float centerX = 0, float centerY = 0, float centerZ = 0): Circle(r, centerX, centerY, centerZ){
            showStroke = false;
            showFill = true;
            makeSmooth();
        }
};

#endif
