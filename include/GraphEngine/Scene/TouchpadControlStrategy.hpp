#pragma once

#include <glfw3.h>
#include <glm/glm.hpp>
#include <GraphEngine/Scene/Scene.hpp>
#include <GraphEngine/Camera/Camera.hpp>
#include <GraphEngine/Scene/ControlStrategy.hpp>

#include <Event/KeyEventListener.hpp>
#include <Event/MouseEventListener.hpp>

class TouchpadControlStrategy : public ControlStrategy, public KeyEventListener, public MouseEventListener {
private:
    float lastX = -1, lastY = -1;

public:
    using ControlStrategy::ControlStrategy;

    void onEvent(KeyEvent& event) override {
        Camera* camera = scene->getCamera();
        if (!camera) return;

        glm::vec3 pos = camera->getPosition();
        glm::vec3 center = camera->getCenter();

        if (event.key == GLFW_KEY_UP) {
            center.y += 2.0f; pos.y += 2.0f;
        } else if (event.key == GLFW_KEY_DOWN) {
            center.y -= 2.0f; pos.y -= 2.0f;
        } else if (event.key == GLFW_KEY_LEFT) {
            center.x -= 2.0f; pos.x -= 2.0f;
        } else if (event.key == GLFW_KEY_RIGHT) {
            center.x += 2.0f; pos.x += 2.0f;
        } else if (event.key == GLFW_KEY_F || event.key == GLFW_KEY_W) {
            camera->zoom(0.9f);
            return;
        } else if (event.key == GLFW_KEY_B || event.key == GLFW_KEY_S) {
            camera->zoom(1.1f);
            return;
        }

        camera->setPosition(pos);
        camera->setCenter(center);
    }

    void onEvent(MouseEvent& event) override {
        Camera* camera = scene->getCamera();
        if (!camera) return;

        if (event.type == MouseEvent::Type::MOVE) {
            if (event.button == GLFW_MOUSE_BUTTON_LEFT && event.action == GLFW_PRESS) {
                if (lastX < 0.0f || lastY < 0.0f) {
                    lastX = event.xpos;
                    lastY = event.ypos;
                    return;
                }

                const float dx = event.xpos - lastX;
                const float dy = event.ypos - lastY;
                lastX = event.xpos;
                lastY = event.ypos;

                int width = 0, height = 0;
                glfwGetWindowSize(glfwGetCurrentContext(), &width, &height);
                const float zDist = glm::length(camera->getPosition() - camera->getCenter());
                const float panScale = (height > 0) ? (zDist / static_cast<float>(height)) : 0.01f;

                glm::vec3 center = camera->getCenter();
                glm::vec3 pos = camera->getPosition();
                center.x -= dx * panScale;
                center.y += dy * panScale;
                pos.x -= dx * panScale;
                pos.y += dy * panScale;
                camera->setCenter(center);
                camera->setPosition(pos);
            } else if (event.button == GLFW_MOUSE_BUTTON_RIGHT && event.action == GLFW_PRESS) {
                if (lastX < 0.0f || lastY < 0.0f) {
                    lastX = event.xpos;
                    lastY = event.ypos;
                    return;
                }

                const float dx = event.xpos - lastX;
                const float dy = event.ypos - lastY;
                lastX = event.xpos;
                lastY = event.ypos;

                int width = 0, height = 0;
                glfwGetWindowSize(glfwGetCurrentContext(), &width, &height);
                const float sensitivityX = 360.0f / static_cast<float>(std::max(1, width));
                const float sensitivityY = 360.0f / static_cast<float>(std::max(1, height));
                camera->rotateAround(camera->getCenter(), -dx * sensitivityX, glm::vec3(0, 1, 0));
                camera->rotateAround(camera->getCenter(), -dy * sensitivityY, glm::vec3(1, 0, 0));
            } else {
                lastX = -1.0f;
                lastY = -1.0f;
            }
        } else if (event.type == MouseEvent::Type::SCROLL) {
            camera->zoom(event.yoffset > 0.0f ? 0.9f : 1.1f);
        }
    }
};
