#ifndef __GRAPHOBJECT_HPP__
#define __GRAPHOBJECT_HPP__

#include <cmath>
#include <limits>
#include <vector>
#include <stdlib.h>
#include <iostream>
#include <algorithm>
#include <functional>

#include <earcut.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <GraphEngine/Core/Shader.hpp>
#include <GraphEngine/Utils/Config.hpp>
#include <GraphEngine/Core/GraphApp.hpp>
#include <GraphEngine/Utils/GraphColor.hpp>
#include <GraphEngine/Utils/intersection_helper.hpp>
#include <GraphEngine/Graphs/GraphObjects/GraphMathObject.hpp>

#include <GraphEngine/Math/Points3D.hpp>

using Point2D = std::pair<float, float>;
using Polygonn = std::vector<std::vector<Point2D>>;

class GraphApp;

class Bezier;

class GraphObject : public GraphMathObject
{

public:
    std::vector<glm::vec3> stroke_prev_points, stroke_next_points, stroke_current_points;

private:
    Bezier bezier;
    glm::vec3 current_end = glm::vec3(0, 0, 0);

    void add(std::vector<glm::vec3> &pts, BezierSegment seg){
        pts.push_back(seg.first());
        pts.push_back(seg.control());
        pts.push_back(seg.last());
    }

public:
    std::pair<float, float> range = {-1, 1};
    int resolution = 500;

public:
    int drawStart = 0, drawSize = 0;

    //specific to this class
    GLuint StrokeVAO = 0, StrokeVBO = 0;
    GLuint FillVAO = 0, FillVBO = 0;
    GLuint CoverVAO = 0, CoverVBO = 0;

    bool stroke_data_initialized = false;
    bool fill_data_initialized = false;

    float use_bezier_always = false;

    Var func_var;

    glm::vec3 (*func)(float, Var) = nullptr;
    glm::vec3 (*updater_func)(float, float) = nullptr;

    std::vector<void(*)(GraphObject*, float)> updaters;

public:
    std::string vertexShaderPath = "./shaders/graph_object/stroke.vert";
    std::string fragmentShaderPath = "./shaders/graph_object/stroke.frag";
    std::string geometricShaderPath = "./shaders/graph_object/stroke.geom";

    std::string fillVertexShaderPath = "./shaders/quadratic_fill/vertex.vs";
    std::string fillFragmentShaderPath = "./shaders/quadratic_fill/fragment.fs";
    std::string fillGeometricShaderPath = "./shaders/quadratic_fill/geometry.gs";

    std::string stencilVertexPath = "./shaders/stencil_fill/vertex.vs";
    std::string stencilFragPath = "./shaders/stencil_fill/stencil_pass.fs";
    std::string coverFragPath = "./shaders/stencil_fill/cover_pass.fs";


    std::vector<GraphColor> colors;

    // Interleaved cubic stroke vertex for GPU upload.
    // Four vertices form one segment: P0, C1, C2, P1.
    // prevPos/nextPos carry the matching point from the previous/next segment.
    struct StrokeVertex {
        glm::vec3 position;
        glm::vec3 prevPos;
        glm::vec3 nextPos;
        glm::vec3 color;      // per-vertex color
        float     capMarker;  // 1.0 = cap, 0.0 = joint
    };

    std::vector<StrokeVertex> stroke_vertices;

    // contains points to draw the fill
    std::vector<glm::vec3> current_fill_points;
    std::vector<uint32_t> fillvertices;

    // contains sub graph of one graph
    std::vector<float> updateStartTime;
    std::vector<float> updateEndTime;

    std::vector<int> sub_path_start_indices;

    Shader *stencil_shader = nullptr;
    Shader *cover_shader = nullptr;

protected:
    void update(float dt) override;
    void applyUpdaterFunction(float dt) override;

    void updateStrokePoints() override;
    void updateFillPoints() override;
    void updatePoints() override;

public:
    void drawStroke(float dt) override;
    void drawFill(float dt) override;

    GraphObject();
    ~GraphObject() {}

    void Init() override;

    void InitStrokeData() override;
    void InitFillData() override;

    
    void setStrokeData() override;
    void setFillData() override;
    
    void initializeStrokeShader() override;
    void initializeFillShader() override;
    
    void uploadStrokeDataToShader() override;
    void uploadFillDataToShader() override;

    void InitSubObject();
    
    void setColor()
    {
        colors.push_back(GraphColor());
    }

    void setColor(GraphColor color)
    {

        colors.push_back(color);
    }

    void setColor(std::vector<GraphColor> color_set)
    {
        this->colors.clear();
        this->colors = color_set;
    }

    void draw(float dt) override
    {
        update(dt);
    }

    void add(GraphMathObject *sub_object) override
    {
        subGraphObjects.push_back(sub_object );
    }

    void interpolate(const GraphMathObject *, float t = 0) override;
    void alignPoints(GraphMathObject*) override;
    
    std::vector<glm::vec3> getAllBezierPoints() override;
    void setAllBezierPoints(const std::vector<glm::vec3>& pts) override;

    void linearInterpolate(int);
    std::vector<glm::vec3> linearInterpolate(std::vector<glm::vec3>, int );
    void functionalInterpolate(int);
    void become(GraphMathObject *target) override;

    void interpolateColor(int);
    
    void start_bezier_path(glm::vec3 start_point) override;
    void add_cubic_bezier_curve_to(glm::vec3 control1, glm::vec3 control2, glm::vec3 end_anchor) override;
    void add_quadratic_bezier_curve_to(glm::vec3 control, glm::vec3 end_anchor) override;
    void add_quadratic_bezier_curve(glm::vec3 start_anchor, glm::vec3 control, glm::vec3 end_anchor);
    void add_cubic_segment(glm::vec3 p0, glm::vec3 c1, glm::vec3 c2, glm::vec3 p1);
    void add_line_to(glm::vec3 end_anchor) override;
    void close_path();
    void build_points_from_bezier() override;
    void subdivide_bezier_curves() override;

    virtual void generatePoints() = 0;
    void makeSmooth();
    void UpdateGraphWithFunction(float);
    void setUpdater(void (*updater_function)(GraphObject*, float), float s_t, float d)
    {
        this->updateStartTime.push_back(s_t);
        this->updateEndTime.push_back(d == -1.0f? d: s_t + d );
        this->updaters.push_back(updater_function);
    }
    void applyColorToVertex() override;

    void setPoints(glm::vec3 p)
    {
        points.push_back(p);
    }

    void setDimension(float minX, float maxX, float minY, float maxY);
    void setDimension(float minX, float maxX, float minY, float maxY, float minZ, float maxZ);

    // contains all the helper functions
    int getSize()
    {
        return (int)points.size();
    }

    int getFillSize(){
        return current_fill_points.size();
    }

    void setDrawStart(int index)
    {
        drawStart = index;
    }
    void setDrawSize(int size)
    {
        drawSize = size;
    }

    void scaleTo(float scale_ratio);
    void fit(float width, float height, float buff = 0.0f);

    //positioning function related to this class not the parent class
    glm::vec3 getPosition(Position pos = Position::NONE);
    glm::vec3 getRelativePosition(glm::vec3 targetPosition, Position pos, glm::vec3 buffer = glm::vec3(0, 0, 0));
    void nextTo(GraphObject *target, Position pos = Position::NONE, float buffer = 0.0f);
};


#endif
