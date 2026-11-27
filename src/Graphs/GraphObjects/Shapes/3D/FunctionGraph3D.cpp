#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/FunctionGraph3D.hpp>

// No static func needed

FunctionGraph3D::FunctionGraph3D(std::function<glm::vec3(float, float, Var)> f, 
                                 Var v,
                                 std::pair<float, float> x_range,
                                 std::pair<float, float> y_range) 
    : func(f), m_var(v)
{
    this->rho_range = x_range;
    this->theta_range = y_range;
    this->resolution = {50, 50};
    this->graph_var = v;
}

glm::vec3 FunctionGraph3D::pointFromUV(float rho, float theta) const {
    return func ? func(rho, theta, graph_var) : glm::vec3(rho, theta, 0.0f);
}

void FunctionGraph3D::Init() {
    ThreeDObject::Init();
}
