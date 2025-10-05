#pragma once
#include <GLFW/glfw3.h>
#include "stb_easy_font.h"
#include <glm/glm.hpp>




// Simple helper: draw ASCII text at pixel position (x,y) in current 2D orthographic projection.
inline void drawText2D(float x, float y, const char* text, float r = 1.f, float g = 1.f, float b = 1.f)
{
    static char verts[100000];              
    int quads = stb_easy_font_print(x, y, (char*)text, nullptr, verts, sizeof(verts));

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glColor3f(r, g, b);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, verts); 
    glDrawArrays(GL_QUADS, 0, quads * 4);
    glDisableClientState(GL_VERTEX_ARRAY);
}


inline void drawText(const std::string& text, glm::vec2 pos, glm::vec2 /*scale*/, glm::vec4 color)
{
    GLFWwindow* w = glfwGetCurrentContext();
    if (!w) return;
    int winW = 0, winH = 0;
    glfwGetWindowSize(w, &winW, &winH);


    const float px = pos.x * (winW / 1.778f);
    const float py = pos.y * (float)winH;

    drawText2D(px, py, text.c_str(), color.r, color.g, color.b);
}