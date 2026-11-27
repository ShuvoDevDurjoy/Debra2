#include <GraphEngine/Core/GraphApp.hpp>
#include <GraphEngine/Graphs/GraphObjects/Shapes/2D/Text.hpp>

// FreeType loads the font at this pixel size:
// glyph coordinates are in 1/64th-pixel units, so the full range is
// BASE_PIXEL_SIZE * 64 units per em (roughly).
// We derive world-space units as: world = ft_unit / (64 * BASE_PIXEL_SIZE) * scale
// This makes scale == "desired cap-height in graph world units".
static const float BASE_PIXEL_SIZE = 100.0f;
static std::vector<uint32_t> decodeUtf8(const std::string& text);

struct DecomposeData {
    GraphMathObject* obj;
    float world_x;    // pen x in world coords (baseline-left origin)
    float world_y;    // pen y in world coords (baseline)
    float world_z;    // pen z in world coords
    float unit_scale; // ft_unit → world unit factor = scale / (64 * BASE_PIXEL_SIZE)
    glm::vec3 contour_start;
    glm::vec3 current_point;
    bool has_contour = false;
};

static glm::vec3 toWorld(const FT_Vector* point, const DecomposeData* data) {
    return glm::vec3(data->world_x + point->x * data->unit_scale,
                     data->world_y + point->y * data->unit_scale,
                     data->world_z);
}

static void closeContour(DecomposeData* data) {
    if (data->has_contour && glm::distance(data->current_point, data->contour_start) > 1e-6f)
        data->obj->add_line_to(data->contour_start);
    data->has_contour = false;
}

static int move_to(const FT_Vector* to, void* user) {
    auto data = (DecomposeData*)user;
    closeContour(data);
    data->contour_start = toWorld(to, data);
    data->current_point = data->contour_start;
    data->has_contour = true;
    data->obj->start_bezier_path(data->contour_start);
    return 0;
}

static int line_to(const FT_Vector* to, void* user) {
    auto data = (DecomposeData*)user;
    data->current_point = toWorld(to, data);
    data->obj->add_line_to(data->current_point);
    return 0;
}

static int conic_to(const FT_Vector* control, const FT_Vector* to, void* user) {
    auto data = (DecomposeData*)user;
    data->current_point = toWorld(to, data);
    data->obj->add_quadratic_bezier_curve_to(toWorld(control, data), data->current_point);
    return 0;
}

static int cubic_to(const FT_Vector* c1, const FT_Vector* c2, const FT_Vector* to, void* user) {
    auto data = (DecomposeData*)user;
    data->current_point = toWorld(to, data);
    data->obj->add_cubic_bezier_curve_to(toWorld(c1, data), toWorld(c2, data), data->current_point);
    return 0;
}

Char::Char(uint32_t codepoint, float x, float y, float z, float scale)
    : codepoint(codepoint), x(x), y(y), z(z), scale(scale)
{
    this->adaptive_tolerance = 0.0005f;
    this->adaptive_max_depth = 10;
    this->adaptive_min_distance = 0.0001f;
    Init();
}

void Char::generatePoints() {
    generateBezierOutline(codepoint, x, y, z, scale);
    updateDimensions();
}

void Char::generateBezierOutline(uint32_t codepoint, float x, float y, float z, float scale) {
    FT_Library ft;
    if (FT_Init_FreeType(&ft)) return;

    FT_Face face;
    if (FT_New_Face(ft, GraphApp::font_path.c_str(), 0, &face)) {
        FT_Done_FreeType(ft);
        return;
    }

    // Load at a fixed reference pixel size.
    // All coordinates from FreeType will be in (1/64 of a pixel) units.
    FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(BASE_PIXEL_SIZE));

    if (FT_Load_Char(face, codepoint, FT_LOAD_NO_BITMAP) || face->glyph->format != FT_GLYPH_FORMAT_OUTLINE) {
        FT_Done_Face(face);
        FT_Done_FreeType(ft);
        return;
    }

    // unit_scale converts FreeType's 1/64-pixel integers → graph world units.
    // scale = desired character height in world units.
    // At BASE_PIXEL_SIZE, a cap-height g≈ BASE_PIXEL_SIZE pixels,
    // and FT coordinates span BASE_PIXEL_SIZE * 64 units vertically.
    // So: world = ft_unit / (64 * BASE_PIXEL_SIZE) * scale
    float unit_scale = scale / (64.0f * BASE_PIXEL_SIZE);

    FT_Outline_Funcs funcs;
    funcs.move_to  = move_to;
    funcs.line_to  = line_to;
    funcs.conic_to = conic_to;
    funcs.cubic_to = cubic_to;
    funcs.shift = 0;
    funcs.delta = 0;

    DecomposeData data{this, x, y, z, unit_scale};
    if (FT_Outline_Decompose(&face->glyph->outline, &funcs, &data) == 0)
        closeContour(&data);

    FT_Done_Face(face);
    FT_Done_FreeType(ft);
    // close_path();
    // Init(GraphObject::drawSize++);
    // build_points_from_bezier();

    // Dimension is now updated via updateDimensions() in generatePoints()
}

Text::Text(const std::string& textStr, float x, float y, float z, float scale)
    : textStr(textStr), x(x), y(y), z(z), scale(scale)
{
    Init();
}

void Text::generatePoints() {
    subGraphObjects.clear();
    float pen_x = x;

    // We need a FreeType face once to measure glyph advances for kerning.
    FT_Library ft;
    if (FT_Init_FreeType(&ft)) return;
    FT_Face face;
    if (FT_New_Face(ft, GraphApp::font_path.c_str(), 0, &face)) {
        FT_Done_FreeType(ft);
        return;
    }
    FT_Set_Pixel_Sizes(face, 0, static_cast<FT_UInt>(BASE_PIXEL_SIZE));

    float unit_scale = scale / (64.0f * BASE_PIXEL_SIZE);
    const float line_start_x = x;
    float pen_y = y;
    FT_UInt previous_glyph = 0;
    for (uint32_t codepoint : decodeUtf8(textStr)) {
        if (codepoint == '\n') {
            pen_x = line_start_x;
            pen_y -= 1.2f * scale;
            previous_glyph = 0;
            continue;
        }

        const FT_UInt glyph_index = FT_Get_Char_Index(face, codepoint);
        if (previous_glyph && glyph_index && FT_HAS_KERNING(face)) {
            FT_Vector kerning{};
            if (FT_Get_Kerning(face, previous_glyph, glyph_index, FT_KERNING_DEFAULT, &kerning) == 0)
                pen_x += kerning.x * unit_scale;
        }

        if (FT_Load_Glyph(face, glyph_index, FT_LOAD_NO_BITMAP)) {
            previous_glyph = glyph_index;
            continue;
        }

        if (face->glyph->format == FT_GLYPH_FORMAT_OUTLINE && face->glyph->outline.n_points > 0) {
            Char* ch = new Char(codepoint, pen_x, pen_y, z, scale);
            ch->setStrokeWidth(0.2f);
            ch->showStroke = false;
            ch->showFill = true;
            ch->fill_colors = fill_colors.empty() ? colors : fill_colors;
            ch->fillOpacity = fillOpacity;
            GraphMathObject::add(ch);
        }
        pen_x += face->glyph->advance.x * unit_scale;
        previous_glyph = glyph_index;
    }

    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    // Update parent text dimensions
    updateDimensions();
}

static std::vector<uint32_t> decodeUtf8(const std::string& text) {
    std::vector<uint32_t> result;
    for (size_t i = 0; i < text.size();) {
        const uint8_t first = static_cast<uint8_t>(text[i]);
        uint32_t codepoint = 0xfffd;
        size_t count = 1;
        if (first < 0x80) codepoint = first;
        else if ((first & 0xe0) == 0xc0 && i + 1 < text.size()) {
            codepoint = ((first & 0x1f) << 6) | (static_cast<uint8_t>(text[i + 1]) & 0x3f);
            count = 2;
        } else if ((first & 0xf0) == 0xe0 && i + 2 < text.size()) {
            codepoint = ((first & 0x0f) << 12) |
                        ((static_cast<uint8_t>(text[i + 1]) & 0x3f) << 6) |
                        (static_cast<uint8_t>(text[i + 2]) & 0x3f);
            count = 3;
        } else if ((first & 0xf8) == 0xf0 && i + 3 < text.size()) {
            codepoint = ((first & 0x07) << 18) |
                        ((static_cast<uint8_t>(text[i + 1]) & 0x3f) << 12) |
                        ((static_cast<uint8_t>(text[i + 2]) & 0x3f) << 6) |
                        (static_cast<uint8_t>(text[i + 3]) & 0x3f);
            count = 4;
        }
        result.push_back(codepoint);
        i += count;
    }
    return result;
}

void Text::setFillColors(std::vector<GraphColor> colors) {
    GraphObject::setFillColors(colors);
    for (GraphMathObject* child : subGraphObjects)
        if (auto* glyph = dynamic_cast<GraphObject*>(child))
            glyph->fill_colors = colors;
}

void Text::setFillOpacity(float opacity) {
    GraphMathObject::setFillOpacity(opacity);
    for (GraphMathObject* child : subGraphObjects)
        child->setFillOpacity(opacity);
}

void Text::setColor(GraphColor color) {
    GraphObject::setColor(color);
    setFillColors({color});
}

void Text::setColor(std::vector<GraphColor> colors) {
    GraphObject::setColor(colors);
    setFillColors(std::move(colors));
}
