#include <GraphEngine/Core/Renderer.hpp>
#include <GraphEngine/Core/GraphApp.hpp> // For window_width / window_height
#include <cstdlib>

void Renderer::Draw(const std::vector<GraphMathObject*>& objects, Camera* camera, float dt) {
    if (!camera) return;

    // Ensure the entire frame starts with a clean stencil and depth buffer
    glClear(GL_STENCIL_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Pass 1: Draw Fills
    for (GraphMathObject* obj : objects) {
        if (!obj->showGraph || !obj->showFill) continue;

        if (GraphObject* gObj = dynamic_cast<GraphObject*>(obj)) {
            renderGraphObjectFill(gObj, camera, dt);
        } else if (ThreeDObject* tObj = dynamic_cast<ThreeDObject*>(obj)) {
            renderThreeDObjectFill(tObj, camera, dt);
        }
    }

    // Pass 2: Draw Strokes
    for (GraphMathObject* obj : objects) {
        if (!obj->showGraph || !obj->showStroke) continue;

        if (GraphObject* gObj = dynamic_cast<GraphObject*>(obj)) {
            renderGraphObjectStroke(gObj, camera, dt);
        } else if (ThreeDObject* tObj = dynamic_cast<ThreeDObject*>(obj)) {
            renderThreeDObjectStroke(tObj, camera, dt);
        }
    }
}

void Renderer::renderGraphObjectFill(GraphObject* gObj, Camera* camera, float dt) {
    if (gObj->fillProgress <= 0.0f) return;

    glm::mat4 view = camera->getViewMatrix();
    glm::mat4 projection = camera->getProjectionMatrix();

    // Stencil Pass Setup
    glEnable(GL_STENCIL_TEST);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE); // no colour output
    glDepthMask(GL_TRUE); // Should be true for stencil test? Wait. 
    // Actually, we don't want to write to depth during STENCIL pass.
    glDepthMask(GL_FALSE);
    glStencilMask(0xFF);
    glStencilFunc(GL_ALWAYS, 0, 0xFF);
    
    // Increment for CW, decrement for CCW -> non-zero fill rule
    glStencilOpSeparate(GL_FRONT, GL_KEEP, GL_KEEP, GL_INCR_WRAP);
    glStencilOpSeparate(GL_BACK, GL_KEEP, GL_KEEP, GL_DECR_WRAP);
    glDisable(GL_CULL_FACE);

    if (gObj->stencil_shader) {
        gObj->stencil_shader->use();
        gObj->stencil_shader->setMat4("model", gObj->resolveModelMatrix());
        gObj->stencil_shader->setMat4("view", view);
        gObj->stencil_shader->setMat4("projection", projection);
        gObj->stencil_shader->setFloat("u_fill_progress", gObj->fillProgress);
        gObj->stencil_shader->setInt("u_curve_count", static_cast<int>(gObj->fill_curves.size()));
    }
    
    gObj->drawFill(dt); // Just binds VAO and issues draw call

    // Cover Pass
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glStencilFunc(GL_NOTEQUAL, 0, 0xFF);
    glStencilOp(GL_ZERO, GL_ZERO, GL_ZERO); // clear stencil after painting

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL); // Ensure it renders even if at same Z if needed, or GL_LESS

    if (gObj->cover_shader) {
        gObj->cover_shader->use();
        gObj->cover_shader->setMat4("model", gObj->resolveModelMatrix());
        gObj->cover_shader->setMat4("view", view);
        gObj->cover_shader->setMat4("projection", projection);
        
        glm::vec3 fc = glm::vec3(0.5f, 1.0f, 0.5f);
        if (!gObj->fill_colors.empty())
            fc = glm::vec3(gObj->fill_colors[0].RED, gObj->fill_colors[0].GREEN, gObj->fill_colors[0].BLUE);
        else if (!gObj->colors.empty())
            fc = glm::vec3(gObj->colors[0].RED, gObj->colors[0].GREEN, gObj->colors[0].BLUE);
            
        gObj->cover_shader->setVec3("u_fill_color", fc.r, fc.g, fc.b);
        gObj->cover_shader->setFloat("u_fill_opacity", gObj->fillOpacity);
        gObj->cover_shader->setFloat("u_fill_progress", gObj->fillProgress);
        gObj->cover_shader->setInt("u_curve_count", static_cast<int>(gObj->fill_curves.size()));
    }

    gObj->drawFill(dt); // Issues draw call again for cover

    glDepthMask(GL_TRUE); 
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_DEPTH_TEST);
}

void Renderer::renderGraphObjectStroke(GraphObject* gObj, Camera* camera, float dt) {
    gObj->updateScreenSpaceTessellation(camera->getViewMatrix(),
                                        camera->getProjectionMatrix(),
                                        static_cast<float>(GraphApp::window_height));
    if (!gObj->stroke_data_initialized || !gObj->stroke_shader) return;

    glm::vec3 camPos = camera->getPosition();
    glm::mat4 view = camera->getViewMatrix();
    glm::mat4 projection = camera->getProjectionMatrix();

    gObj->stroke_shader->use();
    gObj->stroke_shader->setMat4("model", gObj->resolveModelMatrix());
    gObj->stroke_shader->setMat4("view", view);
    gObj->stroke_shader->setMat4("projection", projection);
    gObj->stroke_shader->setVec2("u_screen_size",
                                 static_cast<float>(GraphApp::window_width),
                                 static_cast<float>(GraphApp::window_height));
    gObj->stroke_shader->setVec3("u_camera_position", camPos);
    gObj->stroke_shader->setVec3("u_unit_normal", gObj->stroke_plane_normal);
    gObj->stroke_shader->setFloat("u_flat_stroke", gObj->flat_stroke ? 1.0f : 0.0f);
    gObj->stroke_shader->setFloat("u_joint_roundness", gObj->joint_roundness);

    gObj->stroke_shader->setFloat("u_stroke_opacity", gObj->stroke_opacity);
    gObj->stroke_shader->setFloat("u_line_width", gObj->line_width);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    gObj->drawStroke(dt);
}

void Renderer::renderThreeDObjectFill(ThreeDObject* tObj, Camera* camera, float dt) {
    if (tObj->fill_shader) {
        tObj->fill_shader->use();

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1.0f, 1.0f);

        glm::mat4 view = camera->getViewMatrix();
        glm::mat4 projection = camera->getProjectionMatrix();
        glm::vec3 camPos = camera->getPosition();

        tObj->fill_shader->setMat4("model", tObj->resolveModelMatrix());
        tObj->fill_shader->setMat4("view", view);
        tObj->fill_shader->setMat4("projection", projection);

        tObj->fill_shader->setVec3("lightPos", -10.0f, 10.0f, 10.0f);
        tObj->fill_shader->setVec3("viewPos", camPos);
        tObj->fill_shader->setVec3("u_shading", tObj->reflectiveness, tObj->gloss, tObj->shadow);
        tObj->fill_shader->setFloat("u_fill_opacity", tObj->fillOpacity);
        tObj->fill_shader->setInt("u_has_vertex_colors", tObj->hasVertexColors() ? 1 : 0);
        
        glm::vec3 fc(0.5f, 0.5f, 0.5f);
        if (!tObj->fill_colors.empty()) {
            fc = glm::vec3(tObj->fill_colors[0].RED, tObj->fill_colors[0].GREEN, tObj->fill_colors[0].BLUE);
        }
        tObj->fill_shader->setVec3("objectColor", fc.r, fc.g, fc.b);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDisable(GL_CULL_FACE);
        tObj->sortFillTrianglesByCamera(camPos);
        tObj->drawFill(dt);
        glDisable(GL_POLYGON_OFFSET_FILL);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
    }
}

void Renderer::renderThreeDObjectStroke(ThreeDObject* tObj, Camera* camera, float dt) {
    if (tObj->stroke_shader) {
        tObj->stroke_shader->use();

        glEnable(GL_DEPTH_TEST);

        glm::mat4 view = camera->getViewMatrix();
        glm::mat4 projection = camera->getProjectionMatrix();
        glm::vec3 camPos = camera->getPosition();

        tObj->stroke_shader->setMat4("model", tObj->resolveModelMatrix());
        tObj->stroke_shader->setMat4("view", view);
        tObj->stroke_shader->setMat4("projection", projection);

        tObj->stroke_shader->setFloat("u_progress", tObj->fillProgress);
        tObj->stroke_shader->setInt("u_generation_direction", static_cast<int>(tObj->generation_dir));
        tObj->stroke_shader->setVec2("u_resolution", tObj->resolution.first, tObj->resolution.second);
        tObj->stroke_shader->setFloat("u_stroke_width", tObj->line_width);
        tObj->stroke_shader->setVec2("u_screen_size", (float)GraphApp::window_width, (float)GraphApp::window_height);

        tObj->stroke_shader->setVec3("lightColor", 0.5f, 0.5f, 0.5f);
        tObj->stroke_shader->setVec3("lightPos", camPos);
        tObj->stroke_shader->setVec3("viewPos", camPos);

        glm::vec3 sc(1.0f, 0.67f, 0.67f);
        if (!tObj->stroke_colors.empty()) {
            sc = glm::vec3(tObj->stroke_colors[0].RED, tObj->stroke_colors[0].GREEN, tObj->stroke_colors[0].BLUE);
        }
        tObj->stroke_shader->setVec3("objectColor", sc.r, sc.g, sc.b);

        tObj->drawStroke(dt);

        glDisable(GL_DEPTH_TEST);
    }
}
