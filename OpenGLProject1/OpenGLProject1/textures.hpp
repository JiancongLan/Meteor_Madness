#pragma once
#include <GLFW/glfw3.h>

// Loads an image and builds a GL texture (RGB/RGBA).

GLuint loadTexture2D(const char* path, int* outW = nullptr, int* outH = nullptr);
