#include <GLFW/glfw3.h>

void setupProjection(int w, int h);

// extra projections for scene switching
void setPerspective(int w, int h); 
void setOrtho2D(int w, int h);     

GLFWwindow* StartGLFW(int width, int height, const char* title);
