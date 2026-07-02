#pragma once 

#include <vector>
#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>


class Polygon: public GraphObject{
public: 
    std::vector<std::vector<std::vector<glm::vec3>>> p_points;

public: 
    Polygon(std::vector<std::vector<std::vector<glm::vec3>>>& p_points, bool make_smooth = false){
        this->p_points = p_points;
        if(make_smooth)
            makeSmooth();
        Init();
    }

    void generatePoints() override{
        for(auto &sub_path: p_points){
            for(auto &path: sub_path){
                if(path.size() == 1){
                    add_line_to(path[0]);
                }
                else if(path.size() == 2){
                    add_quadratic_bezier_curve_to(path[0], path[1]);
                }
                else if(path.size() == 3){
                    add_quadratic_bezier_curve(path[0], path[1], path[2]);
                }
                else if(path.size() == 4){
                    add_cubic_segment(path[0], path[1], path[2], path[3]);
                }
            }
        }
    }

};