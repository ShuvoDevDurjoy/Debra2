#ifndef __TEXT_HPP__
#define __TEXT_HPP__

#include <ft2build.h>
#include <GraphEngine/Graphs/GraphObjects/GraphObject.hpp>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include <cstdint>

#define FONT_FAMILY_PATH "./fonts/Ballet_italic_font.ttf"

class Char : public GraphObject {
public:
    Char(uint32_t codepoint, float x = 0, float y = 0, float z = 0, float scale = 0.05f);
    void generateBezierOutline(uint32_t codepoint, float x, float y, float z = 0, float scale = 5.0f);
    void generatePoints() override;
private:
    uint32_t codepoint;
    float x, y, z, scale;
};

class Text : public GraphObject {
public:
    Text(const std::string& text, float x = 0, float y = 0, float z = 0, float scale = 5.0f);
    void generatePoints() override;
    void setFillColors(std::vector<GraphColor> colors);
    void setFillOpacity(float opacity);
    void setColor(GraphColor color);
    void setColor(std::vector<GraphColor> colors);
private:
    std::string textStr;
    float x, y, z, scale;
};

#endif
