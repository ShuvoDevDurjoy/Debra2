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
        FunctionGraph *main_graph = new FunctionGraph(original_func);
        main_graph->setStrokeOpacity(0.2f);
        add(main_graph);
        Rectangle *rect = new Rectangle(10, 10, 0, 0);
        add(rect);
        Circle *circ = new Circle(10, 0, 0);
        circ->setStrokeOpacity(0.2f);
        add(circ);
    }
};
int main()
{
    // MainScene* scene = new MainScene();
    Demo3DScene *scene = new Demo3DScene();
    scene->run();
}