#pragma once


#include <cmath>            
#include <vector>
#include <string>
#include <GLFW/glfw3.h>

struct Object {
    std::string        name;       
    std::vector<float> position;   
    float              radius;     
    float              color[3];   

   
    Object(std::string n, std::vector<float> p, float R, float cr, float cg, float cb)
        : name(std::move(n)), position(std::move(p)), radius(R) {
        color[0] = cr; color[1] = cg; color[2] = cb;
    }

    
    void DrawSphere(int stacks = 20, int slices = 28) const {
        const float PI = 3.14159265358979323846f;

        float cx = position[0], cy = position[1], cz = position[2];
        glColor3f(color[0], color[1], color[2]);

       
        for (int i = 0; i < stacks; ++i) {
            float phi1 = PI * (float)i / (float)stacks - PI * 0.5f; 
            float phi2 = PI * (float)(i + 1) / (float)stacks - PI * 0.5f; 

            float y1 = std::sin(phi1), y2 = std::sin(phi2);   
            float rr1 = std::cos(phi1), rr2 = std::cos(phi2);   

            glBegin(GL_TRIANGLE_STRIP);
            for (int j = 0; j <= slices; ++j) {
                float th = 2.0f * PI * (float)j / (float)slices; 
                float ct = std::cos(th), st = std::sin(th);

                
                float nx2 = rr2 * ct, ny2 = y2, nz2 = rr2 * st; 
                float nx1 = rr1 * ct, ny1 = y1, nz1 = rr1 * st; 

                glNormal3f(nx2, ny2, nz2);
                glVertex3f(cx + radius * nx2, cy + radius * ny2, cz + radius * nz2);

                glNormal3f(nx1, ny1, nz1);
                glVertex3f(cx + radius * nx1, cy + radius * ny1, cz + radius * nz1);
            }
            glEnd();
        }
    }
};
