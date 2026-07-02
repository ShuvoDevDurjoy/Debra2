#include <GraphEngine/Math/Points3D.hpp>

#pragma once

#include <vector>
#include <algorithm>


BezierSegment BezierCurve::first(){
    return curve.front();
}

BezierSegment BezierCurve::last(){
    return curve.back();
}

int BezierCurve::size(){
    return static_cast<int>(curve.size());
}

void BezierCurve::add(BezierSegment seg){
    std::cout<<"Adding segment"<<std::endl;
    curve.push_back(seg);
    std::cout<<"curve length: "<<curve.size()<<std::endl;
}

void BezierCurve::show(){
    std::cout<<"Curve length: "<<curve.size()<<std::endl;
    for(auto &s: curve){
        s.show();
    }
}


void Bezier::add(BezierCurve cur){
    b_curve.push_back(cur);
}

int Bezier::size(int index){
    if(index < b_curve.size()){
        return b_curve[index].size();
    }
    return -1;
}

int Bezier::size(){
    return static_cast<int>(b_curve.size());
}

BezierCurve& Bezier::operator[](int index){
    return b_curve[index];
}

void Bezier::start_new(){
    b_curve.push_back(BezierCurve());
}



void Bezier::add(BezierSegment seg, int index){
    if(index < size()){
        add_segment(b_curve[index], seg);
    }
}

void Bezier::add(BezierSegment seg){
    if(size()==0) start_new();
    add_segment(back(), seg);
}

void Bezier::show(){
    int s = size();
    std::cout<<"Showing Curve with n segments: "<<s<<std::endl;
    for(int i = 0; i < s; ++i){
        std::cout<<"Printing Curve "<<(i + 1)<<std::endl; 
        b_curve[i].show();
        std::cout<<std::endl;
    }
}