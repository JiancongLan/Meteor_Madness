#pragma once
#include <cmath>


inline double deg2rad(double deg) {
    return deg * 3.14159265358979323846 / 180.0;
}


inline double wrapPi(double x) {
    const double PI = 3.14159265358979323846;
    while (x > PI) x -= 2.0 * PI;
    while (x < -PI) x += 2.0 * PI;
    return x;
}


inline double asecCy_to_degCy(double asec) {
    return asec / 3600.0;
}


inline double solveE(double M, double e) {
    double E = M; 
    for (int i = 0; i < 8; ++i) {         
        double f = E - e * std::sin(E) - M;   
        double fp = 1.0 - e * std::cos(E);     
        E -= f / fp;                           
    }
    return E; 
}
