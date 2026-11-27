#pragma once 

#include <vector>
#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>


class Polygon: public GraphObject{
public: 
    std::vector<std::vector<glm::vec3>> p_points;

public: 
    Polygon(std::vector<std::vector<glm::vec3>>& p_points, bool make_smooth = false){
        this->p_points = p_points;
        if(make_smooth)
            makeSmooth();
        Init();
    }

    void generatePoints() override{
        points.clear();
        quadratic_segment_ranges.clear();
        for(auto &p_p: p_points){
            add_quadratic(p_p[0], p_p[1], p_p[2]);
        }
    }

};