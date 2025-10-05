#include <algorithm>
#include <vector>
#include <GLFW/glfw3.h>
#include <cstdio>

#include "gl_setup.hpp"
#include "math.hpp"
#include "orbit.hpp"
#include "elements.hpp"
#include "object.hpp"
#include "camera.hpp"
#include <string>
#include "textures.hpp"
#include "continents.hpp"

// scenes
#include "Scene.hpp"
#include "ImpactScene.hpp"

// window / textures
static const int screenWidth = 800, screenHeight = 600;
static GLuint gEarthTex = 0;
static int    gEarthW = 0, gEarthH = 0;

// mode flags
static bool gShowMap = false;
static bool gMapMode = false;
static bool gCalculatorMode = false;
static impact::Scene gImpactScene;

// window for callbacks
static GLFWwindow* gWindow = nullptr;

// lon/lat helpers
static inline double xToLon(int x, int w) { return (double(x) / double(w)) * 360.0 - 180.0; }
static inline double yToLat(int y, int h) { return (double(y) / double(h)) * 180.0 - 90.0; }

// draw full-screen Earth map
static void drawEarthMap2D() {
    int fbw = 0, fbh = 0;
    glfwGetFramebufferSize(gWindow, &fbw, &fbh);
    setOrtho2D(fbw, fbh);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, gEarthTex);
    glBegin(GL_QUADS);
    glTexCoord2f(0, 0); glVertex2f(0, 0);
    glTexCoord2f(1, 0); glVertex2f(fbw, 0);
    glTexCoord2f(1, 1); glVertex2f(fbw, fbh);
    glTexCoord2f(0, 1); glVertex2f(0, fbh);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

// map click → continent
static void mouseButtonForMap(GLFWwindow* w, int button, int action, int mods) {
    if (!gShowMap || gCalculatorMode) return;
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;

    double cx = 0, cy = 0; glfwGetCursorPos(w, &cx, &cy);

    int winW, winH, fbW, fbH;
    glfwGetWindowSize(w, &winW, &winH);
    glfwGetFramebufferSize(w, &fbW, &fbH);
    double sx = double(fbW) / double(winW);
    double sy = double(fbH) / double(winH);

    int px = int(cx * sx);
    int py = int((winH - cy) * sy);

    double lon = xToLon(px, fbW);
    double lat = yToLat(py, fbH);

    auto name = continentForLonLat(lon, lat);
    if (!name.empty())
        std::fprintf(stdout, "Click: lon=%.1f, lat=%.1f → %s\n", lon, lat, name.c_str());
    else
        std::fprintf(stdout, "Click: lon=%.1f, lat=%.1f → (ocean)\n", lon, lat);
}

// orbit ring helpers
struct OrbitalSet { double a, e, i, Omega, omega; };

inline OrbitalSet elementsAtT(const Elements& el, double T) {
    OrbitalSet o;
    o.a = el.a0 + el.adot * T;
    o.e = el.e0 + el.edot * T;
    double I = deg2rad(el.I0 + el.Idot * T);
    double Om = deg2rad(el.Omega0 + el.Omegadot * T);
    double wp = deg2rad(el.varpi0 + el.varpidot * T);
    o.i = I; o.Omega = Om; o.omega = wp - Om;
    return o;
}

inline void orbitalToEcliptic(double r, double nu, double Omega, double i, double omega,
    double& X, double& Y, double& Z)
{
    double cosO = std::cos(Omega), sinO = std::sin(Omega);
    double cosi = std::cos(i), sini = std::sin(i);
    double u = omega + nu;
    double cosu = std::cos(u), sinu = std::sin(u);

    X = r * (cosO * cosu - sinO * sinu * cosi);
    Y = r * (sinO * cosu + cosO * sinu * cosi);
    Z = r * (sinu * sini);
}

inline void drawOrbitRing(const Elements& el, double T, double AU_TO_PX,
    float r, float g, float b, int segments = 256)
{
    OrbitalSet s = elementsAtT(el, T);
    if (segments < 16) segments = 16;

    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(1.25f);
    glColor4f(r, g, b, 0.35f);

    glBegin(GL_LINE_STRIP);
    for (int k = 0; k <= segments; ++k) {
        double nu = (2.0 * 3.14159265358979323846) * double(k) / double(segments);
        double rr = (s.a * (1.0 - s.e * s.e)) / (1.0 + s.e * std::cos(nu));
        double X, Y, Z;
        orbitalToEcliptic(rr, nu, s.Omega, s.i, s.omega, X, Y, Z);
        glVertex3f(float(X * AU_TO_PX), float(Y * AU_TO_PX), float(Z * AU_TO_PX));
    }
    glEnd();

    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

// simple continent fallback (unused if continents.hpp is present)
static std::string continentApprox(double lon, double lat) {
    if (lat > 10 && lon > -170 && lon < -50) return "North America";
    if (lat < 10 && lat > -60 && lon > -80 && lon < -35) return "South America";
    if (lat > -35 && lon > -10 && lon < 50) return "Africa";
    if (lat > 35 && lon > -10 && lon < 60) return "Europe";
    if (lat > -10 && lon > 60 && lon < 150) return "Asia";
    if (lat < -10 && lon > 110 && lon < 180) return "Australia";
    if (lat < -45 && lon > -180 && lon < 180) return "Antarctica";
    return "Ocean";
}

// map-only mouse callback
static void mapMouseButton(GLFWwindow* w, int button, int action, int mods) {
    if (!gMapMode || gCalculatorMode) return;
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;

    double winX, winY; glfwGetCursorPos(w, &winX, &winY);
    int fbw = 1, fbh = 1; glfwGetFramebufferSize(w, &fbw, &fbh);

    double x = winX, y = double(fbh) - winY;
    double u = x / double(fbw), v = y / double(fbh);
    if (u < 0) u = 0; if (u > 1) u = 1;
    if (v < 0) v = 0; if (v > 1) v = 1;

    double lon = u * 360.0 - 180.0;
    double lat = v * 180.0 - 90.0;

    std::string name = continentApprox(lon, lat);
    std::printf("Clicked lon=%.1f lat=%.1f  -> %s\n", lon, lat, name.c_str());
}

static void bindMapInput(GLFWwindow* w) { glfwSetMouseButtonCallback(w, mapMouseButton); }

// ---------- main ----------
int main() {
    GLFWwindow* window = StartGLFW(screenWidth, screenHeight, "Solar System");
    if (!window) return 1;

    gEarthTex = loadTexture2D("land_shallow_topo_2048.jpg", &gEarthW, &gEarthH);
    if (!gEarthTex) std::fprintf(stderr, "Failed to load land_shallow_topo_2048.jpg\n");
    gWindow = window;

    // map clicks + keep orbit camera
    glfwSetMouseButtonCallback(window, [](GLFWwindow* w, int b, int a, int m) {
        mouseButtonForMap(w, b, a, m);
        });

    OrbitCamera cam; cam.bind(window);

    Object sun("Sun", { 0,0,0 }, 70.0f, 1.00f, 0.95f, 0.60f);
    Object merc("Mercury", { 0,0,0 }, 8.0f, 0.85f, 0.78f, 0.70f);
    Object venus("Venus", { 0,0,0 }, 12.0f, 0.95f, 0.85f, 0.65f);
    Object earth("Earth", { 0,0,0 }, 12.0f, 0.60f, 0.80f, 1.00f);
    Object mars("Mars", { 0,0,0 }, 10.0f, 0.95f, 0.55f, 0.45f);
    Object jup("Jupiter", { 0,0,0 }, 24.0f, 0.93f, 0.86f, 0.75f);
    Object sat("Saturn", { 0,0,0 }, 20.0f, 0.95f, 0.88f, 0.74f);
    Object ura("Uranus", { 0,0,0 }, 18.0f, 0.75f, 0.88f, 0.95f);
    Object nep("Neptune", { 0,0,0 }, 18.0f, 0.65f, 0.78f, 0.95f);
    Object moon("Moon", { 0,0,0 }, 4.0f, 0.85f, 0.85f, 0.90f);

    const double AU_TO_PX = 220.0;
    double t_days = 0.0;
    const double days_per_frame = 2.0;

    bool mWasDown = false, cWasDown = false;

    while (!glfwWindowShouldClose(window)) {
        // toggle map (M)
        bool mNow = glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS;
        if (mNow && !mWasDown) {
            gMapMode = !gMapMode;
            if (gMapMode) { bindMapInput(window); gCalculatorMode = false; }
            else { cam.bind(window); }
        }
        mWasDown = mNow;

        // toggle calculator (C) from map
        bool cNow = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;
        if (cNow && !cWasDown) {
            if (gMapMode) { gCalculatorMode = !gCalculatorMode; if (gCalculatorMode) gImpactScene.enter(); }
        }
        cWasDown = cNow;

        // ESC: close calculator or quit
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            if (gCalculatorMode) gCalculatorMode = false;
            else glfwSetWindowShouldClose(window, GLFW_TRUE);
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // calculator scene
        if (gCalculatorMode) {
            int fbw = 0, fbh = 0; glfwGetFramebufferSize(window, &fbw, &fbh);
            setOrtho2D(fbw, fbh);
            gImpactScene.handleInputs();
            gImpactScene.updateAndDraw();
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }

        // update time
        t_days += days_per_frame;
        double T = t_days / 36525.0;

        auto place = [&](const Elements& el, Object& obj) {
            double x, y, z; planet_pos_AU(el, T, x, y, z);
            obj.position = { (float)(x * AU_TO_PX), (float)(y * AU_TO_PX), (float)(z * AU_TO_PX) };
            };
        place(MER, merc); place(VEN, venus); place(EAR, earth); place(MAR, mars);
        place(JUP, jup);  place(SAT, sat);   place(URA, ura);   place(NEP, nep);

        // moon around Earth
        {
            double ex = earth.position[0] / AU_TO_PX;
            double ey = earth.position[1] / AU_TO_PX;
            double ez = earth.position[2] / AU_TO_PX;

            double mx, my, mz;
            circular_pos_AU(0.00257, 27.321661, t_days, 0.0, 5.145, 125.0, mx, my, mz);

            moon.position = {
                (float)((ex + mx) * AU_TO_PX),
                (float)((ey + my) * AU_TO_PX),
                (float)((ez + mz) * AU_TO_PX)
            };
        }

        auto len2 = [](const Object& o) {
            return double(o.position[0]) * o.position[0] +
                double(o.position[1]) * o.position[1] +
                double(o.position[2]) * o.position[2];
            };
        double maxR = std::sqrt(std::max({
            len2(merc), len2(venus), len2(earth), len2(mars),
            len2(jup),  len2(sat),   len2(ura),   len2(nep)
            }));

        float base = float(maxR * 1.3 + 600.0);
        if (cam.dist < base * 0.1f) cam.dist = base * 0.1f;
        if (cam.dist > base * 5.0f) cam.dist = base * 5.0f;

        glLoadIdentity();
        GLfloat lightPos[4] = { 0.f,0.f,0.f,1.f };
        glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

        // quick map branch
        if (gShowMap) {
            drawEarthMap2D();
            glfwSwapBuffers(window);
            glfwPollEvents();
            continue;
        }

        // 3D scene
        cam.apply();
        sun.DrawSphere();
        merc.DrawSphere();  venus.DrawSphere();  earth.DrawSphere();  moon.DrawSphere();
        mars.DrawSphere();  jup.DrawSphere();    sat.DrawSphere();
        ura.DrawSphere();   nep.DrawSphere();

        drawOrbitRing(MER, T, AU_TO_PX, 0.85f, 0.80f, 0.70f);
        drawOrbitRing(VEN, T, AU_TO_PX, 0.95f, 0.85f, 0.65f);
        drawOrbitRing(EAR, T, AU_TO_PX, 0.60f, 0.80f, 1.00f);
        drawOrbitRing(MAR, T, AU_TO_PX, 1.00f, 0.55f, 0.45f);
        drawOrbitRing(JUP, T, AU_TO_PX, 0.95f, 0.88f, 0.75f);
        drawOrbitRing(SAT, T, AU_TO_PX, 0.95f, 0.88f, 0.74f);
        drawOrbitRing(URA, T, AU_TO_PX, 0.75f, 0.88f, 0.95f);
        drawOrbitRing(NEP, T, AU_TO_PX, 0.65f, 0.78f, 0.95f);

        // optional extra map pass
        if (gMapMode) {
            int fbw, fbh; glfwGetFramebufferSize(window, &fbw, &fbh);
            glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); glOrtho(0, fbw, 0, fbh, -1, 1);
            glMatrixMode(GL_MODELVIEW);  glPushMatrix(); glLoadIdentity();

            glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST);
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, gEarthTex);
            glBegin(GL_QUADS);
            glTexCoord2f(0, 0); glVertex2f(0, 0);
            glTexCoord2f(1, 0); glVertex2f(fbw, 0);
            glTexCoord2f(1, 1); glVertex2f(fbw, fbh);
            glTexCoord2f(0, 1); glVertex2f(0, fbh);
            glEnd();
            glDisable(GL_TEXTURE_2D);

            glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING);
            glMatrixMode(GL_MODELVIEW);  glPopMatrix();
            glMatrixMode(GL_PROJECTION); glPopMatrix();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
