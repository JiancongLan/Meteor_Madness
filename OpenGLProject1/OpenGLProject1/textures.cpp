#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"        // put stb_image.h next to your .cpp files
#include "textures.hpp"
#include <cstdio>

GLuint loadTexture2D(const char* path, int* outW, int* outH) {
    stbi_set_flip_vertically_on_load(true);   // so (0,0) is bottom-left for us
    int w = 0, h = 0, n = 0;
    unsigned char* data = stbi_load(path, &w, &h, &n, 0);
    if (!data) {
        std::fprintf(stderr, "Failed to load image: %s\n", path);
        return 0;
    }

    GLenum fmt = (n == 4) ? GL_RGBA : GL_RGB;

    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
#if defined(GL_CLAMP_TO_EDGE)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
#else
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
#endif
    glTexImage2D(GL_TEXTURE_2D, 0, (fmt == GL_RGBA ? GL_RGBA : GL_RGB), w, h, 0, fmt, GL_UNSIGNED_BYTE, data);

    stbi_image_free(data);
    if (outW) *outW = w;
    if (outH) *outH = h;
    return tex;
}
