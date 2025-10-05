#include "ImpactScene.hpp"
#include "text.hpp"        // drawText2D
#include "gl_setup.hpp"    // setOrtho2D
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cstdio>

// helpers
template <typename T>
static inline T clampv(T x, T lo, T hi) { return x < lo ? lo : (x > hi ? hi : x); }

// set pixel-space ortho using framebuffer size, reset modelview
static inline void ensureOrtho2D() {
    GLFWwindow* w = glfwGetCurrentContext();
    if (!w) return;
    int fbw = 0, fbh = 0; glfwGetFramebufferSize(w, &fbw, &fbh);
    setOrtho2D(fbw, fbh);
    glLoadIdentity();
}

// scale HUD with window height
static float hudScaleFromFB() {
    GLFWwindow* w = glfwGetCurrentContext();
    int fbw = 0, fbh = 0; glfwGetFramebufferSize(w, &fbw, &fbh);
    float s = (float)fbh / 540.0f; if (s < 1.0f) s = 1.0f; return s;
}

// draw a line at top-left layout (flip Y), with scale
static inline void drawText_TopLeft(const char* s, float x, float y_from_top, float scale,
    float r = 1.f, float g = 1.f, float b = 1.f) {
    GLFWwindow* w = glfwGetCurrentContext();
    int fbw = 0, fbh = 0; glfwGetFramebufferSize(w, &fbw, &fbh);

    glPushMatrix();
    glTranslatef(0.0f, (float)fbh, 0.0f);
    glScalef(1.0f, -1.0f, 1.0f);
    glTranslatef(x, y_from_top, 0.0f);
    glScalef(scale, scale, 1.0f);
    drawText2D(0.0f, 0.0f, s, r, g, b);
    glPopMatrix();
}

// print a line and advance Y
static inline void line_px(const char* s, float& x, float& y_top, float scale, float lh_px) {
    drawText_TopLeft(s, x, y_top, scale);
    y_top += lh_px;
}

namespace impact {

    void Scene::enter() {
        data_ = SceneData{};
        data_.in.name = "MeteorX";
        data_.dirty = true;
        ensureOrtho2D();
    }

    void Scene::handleInputs() {
        GLFWwindow* w = glfwGetCurrentContext();
        if (!w) return;

        auto pressed = [&](int key) { return glfwGetKey(w, key) == GLFW_PRESS; };
        bool ch = false;

        // I/K: velocity ±500 m/s
        if (pressed(GLFW_KEY_I)) { data_.in.velocity_m_s += 500.0; ch = true; }
        if (pressed(GLFW_KEY_K)) { double v = data_.in.velocity_m_s - 500.0; data_.in.velocity_m_s = (v < 0.0) ? 0.0 : v; ch = true; }

        // O/L: diameter ±10 m
        if (pressed(GLFW_KEY_O)) { data_.in.diameter_m += 10.0; ch = true; }
        if (pressed(GLFW_KEY_L)) { double d = data_.in.diameter_m - 10.0; data_.in.diameter_m = (d < 0.0) ? 0.0 : d; ch = true; }

        // U/J: entry angle ±2°
        if (pressed(GLFW_KEY_U)) { data_.in.entry_angle_deg = clampv(data_.in.entry_angle_deg + 2.0, 1.0, 90.0); ch = true; }
        if (pressed(GLFW_KEY_J)) { data_.in.entry_angle_deg = clampv(data_.in.entry_angle_deg - 2.0, 1.0, 90.0); ch = true; }

        // [ / ]: altitude ±1,000,000 m
        if (pressed(GLFW_KEY_LEFT_BRACKET)) { double a = data_.in.altitude_m - 1000000.0; data_.in.altitude_m = (a < 0.0) ? 0.0 : a; ch = true; }
        if (pressed(GLFW_KEY_RIGHT_BRACKET)) { data_.in.altitude_m += 1000000.0; ch = true; }

        // R: recompute
        if (pressed(GLFW_KEY_R)) ch = true;

        if (ch) data_.dirty = true;
    }

    void Scene::updateAndDraw() {
        if (data_.dirty) {
            data_.out = calc_.run(data_.in);
            data_.dirty = false;
        }

        ensureOrtho2D();

        float scale = hudScaleFromFB();
        float lh = 18.0f * scale;
        float x = 20.0f * scale;
        float y = 40.0f * scale;

        char buf[256];

        line_px("Impact Calculator", x, y, scale, lh);
        line_px("------------------", x, y, scale, lh);

        std::snprintf(buf, sizeof(buf), "Name: %s", data_.in.name.c_str());          line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "Diameter (m): %.1f", data_.in.diameter_m);            line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "Velocity (m/s): %.0f", data_.in.velocity_m_s);          line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "Angle (deg): %.1f", data_.in.entry_angle_deg);       line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "Altitude (m): %.0f", data_.in.altitude_m);            line_px(buf, x, y, scale, lh);

        y += (10.0f * scale);

        std::snprintf(buf, sizeof(buf), "Impact v (m/s): %.1f", data_.out.impact_velocity_m_s); line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "Mass survive (kg): %.3e", data_.out.surviving_mass_kg);   line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "KE (J): %.3e", data_.out.kinetic_energy_j);    line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "TNT (tons): %.3f", data_.out.tnt_equivalent_tons); line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "Crater (m): %.1f", data_.out.crater_diameter_m);   line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "1-psi radius (m): %.0f", data_.out.damage.radius_1psi_m); line_px(buf, x, y, scale, lh);
        std::snprintf(buf, sizeof(buf), "Tier: %s", data_.out.tier.c_str());        line_px(buf, x, y, scale, lh);

        y += (10.0f * scale);
        line_px("Controls: I/K vel  O/L dia  U/J angle  [/] alt  R recompute  ESC back", x, y, scale, lh);
    }

} 
