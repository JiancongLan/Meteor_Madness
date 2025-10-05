#include "gl_setup.hpp"
#include <iostream>
#include <cmath>


void setPerspective(int w, int h) {
    if (w <= 0) w = 1; if (h <= 0) h = 1;
    glViewport(0, 0, w, h);
    float aspect = float(w) / float(h);
    float nearZ = 1.0f, farZ = 50000.0f, fovDeg = 60.0f;
    float f = 1.0f / std::tan(fovDeg * 0.5f * 3.1415926535f / 180.0f);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    float top = nearZ / f, right = top * aspect;
    glFrustum(-right, right, -top, top, nearZ, farZ);
    glMatrixMode(GL_MODELVIEW);
}


void setOrtho2D(int w, int h) {
    if (w <= 0) w = 1; if (h <= 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    glOrtho(0, w, 0, h, -1, 1);   // pixels, origin bottom-left
    glMatrixMode(GL_MODELVIEW);
}


void setupProjection(int w, int h) {
    if (w <= 0) w = 1; if (h <= 0) h = 1;
    glViewport(0, 0, w, h);

    float aspect = float(w) / float(h);
    float nearZ = 1.0f, farZ = 50000.0f, fovDeg = 60.0f;
    float f = 1.0f / std::tan(fovDeg * 0.5f * 3.1415926535f / 180.0f);

    glMatrixMode(GL_PROJECTION); glLoadIdentity();
    float top = nearZ / f, right = top * aspect;
    glFrustum(-right, right, -top, top, nearZ, farZ);

    glMatrixMode(GL_MODELVIEW);
}

GLFWwindow* StartGLFW(int width, int height, const char* title) {
    if (!glfwInit()) { std::cerr << "Failed to init GLFW\n"; return nullptr; }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);

    GLFWwindow* window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    if (!window) { std::cerr << "Failed to create window\n"; glfwTerminate(); return nullptr; }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    int fbw, fbh; glfwGetFramebufferSize(window, &fbw, &fbh);
    setupProjection(fbw, fbh);

    glfwSetFramebufferSizeCallback(window, [](GLFWwindow*, int w, int h) { setupProjection(w, h); });

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING); glEnable(GL_LIGHT0);
    GLfloat diffuse[4] = { 0.9f,0.9f,0.9f,1.0f };
    GLfloat ambient[4] = { 0.18f,0.18f,0.22f,1.0f };
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
    return window;
}
