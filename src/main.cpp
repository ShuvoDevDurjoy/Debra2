#include "Debra.hpp"
#include <AudioEngine/Sound.hpp>

glm::vec3 original_func(float t, Var var)
{
    float x = t;
    float y = sin(t * 2.0f);
    float z = 0;
    return glm::vec3(x, y, z);
    ;
}

class Demo3DScene : public TwoDScene<ManualControl>
{
public:
    Demo3DScene() : TwoDScene<ManualControl>(1200, 600, 50.0f)
    {
        // 1. Extreme scale polygon testing mathematically flat/sharp segments
        std::vector<std::vector<std::vector<glm::vec3>>> extreme_p = {{
            {glm::vec3(0, 0, 0), glm::vec3(0.01, 0.01, 0), glm::vec3(80, 80, 0)},     // Flat but huge scale gap
            {glm::vec3(80, 80, 0), glm::vec3(85, -30, 0), glm::vec3(30, -50, 0)}, 
            {glm::vec3(30, -50, 0), glm::vec3(15, -60, 0), glm::vec3(-20, -10, 0)},
            {glm::vec3(-20, -10, 0), glm::vec3(-10, -5, 0), glm::vec3(0, 0, 0)}       // Tiny details near origin
        }};
        Polygon *extreme_poly = new Polygon(extreme_p, false);
        extreme_poly->setStrokeWidth(6.0f);
        extreme_poly->close_path();
        // add(extreme_poly);


        std::vector<std::vector<std::vector<glm::vec3>>> extreme_p2 = {{
            {glm::vec3(-20, 0, 0), glm::vec3(-15, 0, 0), glm::vec3(-10, 0, 0)}, 
            {glm::vec3(-10, 0, 0), glm::vec3(0, 20, 0), glm::vec3(10, 0, 0)},
            {glm::vec3(10, 0, 0), glm::vec3(15, -10, 0), glm::vec3(20, 0, 0)}
        }};

        Polygon *extreme_poly2 = new Polygon(extreme_p2, false);
        extreme_poly2->setStrokeOpacity(0.2f);
        extreme_poly2->setStrokeWidth(10.0f);
        add(extreme_poly2);

        std::vector<std::vector<std::vector<glm::vec3>>> rectangle = {
            {{glm::vec3(-10, -10, 0), glm::vec3(-10, 0, 0), glm::vec3(-10, 10, 0)},
             {glm::vec3(-10, 10, 0), glm::vec3(0, 10, 0), glm::vec3(10, 10, 0)},
             {glm::vec3(10, 10, 0), glm::vec3(10, 0, 0), glm::vec3(10, -10, 0)},
             {glm::vec3(10, -10, 0), glm::vec3(0, -10, 0), glm::vec3(-10, -10, 0)}},
            {{glm::vec3(-20, 0, 0), glm::vec3(-15, 0, 0), glm::vec3(-10, 0, 0)},
             {glm::vec3(-10, 0, 0), glm::vec3(0, 20, 0), glm::vec3(10, 0, 0)},
             {glm::vec3(10, 0, 0), glm::vec3(15, -10, 0), glm::vec3(20, 0, 0)}}};

        Polygon *rect_poly = new Polygon(rectangle, false);
        rect_poly->setStrokeWidth(5.0f);
        rect_poly->setStrokeOpacity(0.2f);
        // add(rect_poly);

        // 2. High density star with very sharp miters/joins (compiled from Star.hpp)
        Star *dense_star = new Star(20.0f, 18.0f, 40, -30.0f, 20.0f);
        dense_star->setStrokeWidth(2.5f);
        // add(dense_star);

        // 3. Spiky Function Graph to test dense parametric bezier subdivisions
        FunctionGraph *spiky_graph = new FunctionGraph(
            [](float t, Var var) { return glm::vec3(t, sin(t * 10.0f) * 5.0f, 0); }, 
            {-20.0f, 20.0f, 0.025f}, true
        );
        spiky_graph->setStrokeWidth(3.0f);
        // add(spiky_graph);

        // 4. Overlapping circles for thickness/opacity tests
        Circle *circ1 = new Circle(10, 20, -20);
        circ1->setStrokeWidth(12.0f);
        // add(circ1);
        
        Circle *circ2 = new Circle(10, 25, -20);
        circ2->setStrokeWidth(2.0f);
        // add(circ2);
    }
};
int main()
{
    // MainScene* scene = new MainScene();
    Demo3DScene *scene = new Demo3DScene();
    scene->run();
}