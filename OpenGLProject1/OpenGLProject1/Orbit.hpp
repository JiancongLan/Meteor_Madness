#pragma once
#include <cmath>        
#include "elements.hpp" 
#include "math.hpp"     


inline void planet_pos_AU(const Elements& el, double T,
    double& x, double& y, double& z)
{
    
    double a = el.a0 + el.adot * T;          
    double e = el.e0 + el.edot * T;          
    double I = deg2rad(el.I0 + el.Idot * T); 
    double L = deg2rad(el.L0 + el.Ldot * T); 
    double Om = deg2rad(el.Omega0 + el.Omegadot * T); 
    double wpi = deg2rad(el.varpi0 + el.varpidot * T); 

   
    double M = wrapPi(L - wpi);

    
    double E = solveE(M, e);

   
    double cosE = std::cos(E), sinE = std::sin(E);
    double r = a * (1.0 - e * cosE);                          
    double nu = std::atan2(std::sqrt(1.0 - e * e) * sinE,        
        cosE - e);

    
    double w = wpi - Om;           
    double u = w + nu;             

    double cosO = std::cos(Om), sinO = std::sin(Om);
    double cosI = std::cos(I), sinI = std::sin(I);
    double cosu = std::cos(u), sinu = std::sin(u);

    
    x = r * (cosO * cosu - sinO * sinu * cosI);
    y = r * (sinO * cosu + cosO * sinu * cosI);
    z = r * (sinu * sinI);
}


inline void circular_pos_AU(double radius_AU, double period_days, double t_days,
    double phase_deg, double inc_deg, double Omega_deg,
    double& x, double& y, double& z)
{
    
    const double n = 2.0 * 3.14159265358979323846 / period_days;

    
    double M = n * t_days + deg2rad(phase_deg);

    
    double I = deg2rad(inc_deg);
    double Om = deg2rad(Omega_deg);
    double cosO = std::cos(Om), sinO = std::sin(Om);
    double cosI = std::cos(I), sinI = std::sin(I);
    double cosu = std::cos(M), sinu = std::sin(M);

    x = radius_AU * (cosO * cosu - sinO * sinu * cosI);
    y = radius_AU * (sinO * cosu + cosO * sinu * cosI);
    z = radius_AU * (sinu * sinI);
}
