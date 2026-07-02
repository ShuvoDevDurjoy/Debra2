#pragma once

#include <vector>
#include <iostream>
#include <algorithm>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>


struct BezierSegment{
    glm::vec3 anchor_1;
    glm::vec3 b_control;
    glm::vec3 anchor_2;
    BezierSegment(glm::vec3 p0, glm::vec3 c, glm::vec3 p1){
        anchor_1 = p0;
        b_control = c;
        anchor_2 = p1;
    }

    glm::vec3 first(){return anchor_1;}
    glm::vec3 control(){return b_control;}
    glm::vec3 last(){return anchor_2;}

    void show(){
        std::cout<<"("<<anchor_1.x<<", "<<anchor_1.y<<", "<<anchor_1.z<<"), ";
        std::cout<<"("<<b_control.x<<", "<<b_control.y<<", "<<b_control.z<<"), ";
        std::cout<<"("<<anchor_2.x<<", "<<anchor_2.y<<", "<<anchor_2.z<<")";
        std::cout<<std::endl;
    }
};

class BezierCurve{
public: 
    std::vector<BezierSegment> curve;
public: 
    BezierSegment first();

    BezierSegment last();

    int size();

    void add(BezierSegment seg);

    void show();

};

class Bezier{
public: 
    std::vector<BezierCurve> b_curve;

private: 
    void add_segment(BezierCurve &cur, BezierSegment &seg){
        cur.add(seg);
    }

public: 
    void add_curve(BezierCurve cur);

    BezierCurve& back(){
        return b_curve.back();
    }

    void add(BezierCurve cur);
    void add(BezierSegment seg);
    void add(BezierSegment seg, int index);

    int size(int index);
    int size();

    BezierCurve& operator[](int index);

    void start_new();

    void show();
};