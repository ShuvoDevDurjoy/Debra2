#include "Debra.hpp"
#include <AudioEngine/Sound.hpp>

glm::vec3 original_func(float t, Var var)
{
    float x = t;
    float y = 3 * pow(x, 5) - 5 * pow(x, 3);
    float z = 0;
    return glm::vec3(x, y, z);
    ;
}

class Demo3DScene : public TwoDScene<ManualControl>
{
public:
    Demo3DScene() : TwoDScene<ManualControl>(1200, 600, 50.0f)
    {
        FunctionGraph *main_graph = new FunctionGraph(original_func, {-2, 2, 0.1f}, true);
        main_graph->setStrokeOpacity(0.8f);
        main_graph->setMiterLimit(10.0f);
        add(main_graph);
        Rectangle *rect = new Rectangle(10, 10, 0, 0);
        rect->setStrokeOpacity(0.8f);
        add(rect);
        Circle *circ = new Circle(10, 0, 0);
        main_graph->setStrokeWidth(10);
        circ->setStrokeOpacity(0.8f);
        add(circ);

        std::vector<glm::vec3> p = {
            glm::vec3(-10, -10, 0), 
            glm::vec3(-20, 0, 0), 
            glm::vec3(-15, 5, 0), 
            glm::vec3(0, 20, 0)
        };

        std::vector<std::vector<glm::vec3>> p_poly = {p};
        Polygon* poly = new Polygon(p_poly, false);
        add(poly);

        // Transition* sc = new Transition(rect, circ);
        // play(sc, 5);

    }
};
int main()
{
    // MainScene* scene = new MainScene();
    Demo3DScene *scene = new Demo3DScene();
    scene->run();
}