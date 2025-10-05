#pragma once
#include <GLFW/glfw3.h>
#include <cmath>

struct OrbitCamera {
    double yaw = 30.0;
    double pitch = 15.0;
    float  dist = 3000.0f;

    bool   dragging = false;
    double lastX = 0.0, lastY = 0.0;

    static OrbitCamera*& current() {
        static OrbitCamera* s = nullptr; return s;
    }


    void bind(GLFWwindow* w) {
        current() = this;
        glfwSetScrollCallback(w, [](GLFWwindow*, double, double yoff) {
            auto* c = current(); if (!c) return;
            c->dist *= (float)std::pow(0.8, yoff);
            if (c->dist < 50.f)    c->dist = 50.f;
            if (c->dist > 50000.f) c->dist = 50000.f;
            });
        glfwSetMouseButtonCallback(w, [](GLFWwindow* w, int button, int action, int) {
            auto* c = current(); if (!c) return;
            if (button == GLFW_MOUSE_BUTTON_LEFT) {
                if (action == GLFW_PRESS) { c->dragging = true; glfwGetCursorPos(w, &c->lastX, &c->lastY); }
                else c->dragging = false;
            }
            });
        glfwSetCursorPosCallback(w, [](GLFWwindow*, double x, double y) {
            auto* c = current(); if (!c || !c->dragging) return;
            double dx = x - c->lastX, dy = y - c->lastY; c->lastX = x; c->lastY = y;
            c->yaw += dx * 0.3;
            c->pitch += dy * 0.3;
            if (c->pitch > 89.0) c->pitch = 89.0;
            if (c->pitch < -89.0) c->pitch = -89.0;
            });
    }


    void apply() const {
        glRotatef((float)pitch, 1.f, 0.f, 0.f);
        glRotatef((float)yaw, 0.f, 1.f, 0.f);
        glTranslatef(0.f, 0.f, -dist);
    }
};
#pragma once  i have two more file just wait 
