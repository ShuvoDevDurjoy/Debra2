#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <GraphEngine/Scene/Scene.hpp>

#include <GraphEngine/Graphs/GraphObjects/TestObject.hpp>
#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>
#include <GraphEngine/Graphs/GraphObjects/ThreeDObject.hpp>
#include <GraphEngine/Graphs/GraphObjects/GraphMathObject.hpp>
#include <GraphEngine/Graphs/GraphObjects/Group.hpp>

#include <GraphEngine/Graphs/GraphObjects/Graphing/Line.hpp>
#include <GraphEngine/Graphs/GraphObjects/Graphing/GridBox.hpp>
#include <GraphEngine/Graphs/GraphObjects/Graphing/NumberLine.hpp>
#include <GraphEngine/Graphs/GraphObjects/Graphing/NumberPlane.hpp>
#include <GraphEngine/Graphs/GraphObjects/Graphing/FunctionGraph.hpp>
#include <GraphEngine/Graphs/GraphObjects/ThreeDAxes.hpp>

#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/Star.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/Text.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/Arrow.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/Circle.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/Polygon.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/Rectangle.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/BasePolygon.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/CurvedArrow.hpp>

#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/Arrow3D.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/Cube3D.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/Cylinder.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/FunctionGraph3D.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/Sphere.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/Torus.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/Line3D.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/Text3D.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/3D/CurvedArrow3D.hpp>

#include <GraphEngine/Animations/Fade.hpp>
#include <GraphEngine/Animations/Creation.hpp>
#include <GraphEngine/Animations/Translate.hpp>
#include <GraphEngine/Animations/Animation.hpp>
#include <GraphEngine/Animations/Transition.hpp>
#include <GraphEngine/Animations/Transform.hpp>
#include <GraphEngine/Animations/CameraAnimation.hpp>

#include <GraphEngine/Camera/Camera.hpp>

#include <GraphEngine/Math/Var.hpp>
#include <GraphEngine/Math/Vec2.hpp>
#include <GraphEngine/Math/Vec3.hpp>
