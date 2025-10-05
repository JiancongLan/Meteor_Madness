#include "ImpactCalc.hpp"
#include <cmath>
#include <algorithm>
#include <utility>

namespace impact {

    // ---- constants (scoped) ----
    constexpr double PI = 3.141592653589793238462643383279502884;
    constexpr double G_CONST = 6.67430e-11;
    constexpr double EARTH_MASS = 5.97219e24;
    constexpr double EARTH_RADIUS = 6.371e6;
    constexpr double RHO0 = 1.225;
    constexpr double SCALE_HEIGHT = 7500.0;
    constexpr double TARGET_DENSITY = 2500.0;
    constexpr double JOULES_PER_TON_TNT = 4.184e9;

    // ---- small helpers (avoid std::clamp, M_PI, etc.) ----
    static inline double clampd(double x, double lo, double hi) {
        return (x < lo) ? lo : (x > hi) ? hi : x;
    }
    static inline double rho(double h) {
        if (h < 0.0) h = 0.0;
        return RHO0 * std::exp(-h / SCALE_HEIGHT);
    }
    static inline double area_from_d(double d) {
        const double r = 0.5 * d;
        return PI * r * r;
    }
    static inline std::pair<int, const char*> tier(double e) {
        if (e < 2.092e7)  return { 1,  "Wall Level" };
        if (e < 4.6e10)   return { 2,  "Building Level" };
        if (e < 4.18e12)  return { 3,  "City Block Level" };
        if (e < 4.18e15)  return { 4,  "Town Level" };
        if (e < 4.18e21)  return { 5,  "City Level" };
        if (e < 3.18e24)  return { 6,  "Country Level" };
        if (e < 1.86e25)  return { 7,  "Continent Level" };
        if (e < 1.24e29)  return { 8,  "Multi-Continental Level" };
        if (e < 1.81e30)  return { 9,  "Moon Level" };
        return { 10, "Planetary Level" };
    }

    ImpactResult Calculator::run(const MeteorInput& in) const {
        ImpactResult r;

        // mass (compute if zero)
        double m = (in.mass_kg > 0.0)
            ? in.mass_kg
            : (PI / 6.0) * std::pow(in.diameter_m, 3.0) * in.density_kg_m3;

        const double A = area_from_d(in.diameter_m);

        // geometry
        const double theta = in.entry_angle_deg * PI / 180.0; 
        double s = std::sin(theta);
        if (s <= 0.0) s = 1e-6;

        // initial altitude
        double h = (in.altitude_m < 1e8) ? in.altitude_m : 1e8;

        // gravity-accelerated entry (vacuum energy)
        const double v0 = in.velocity_m_s;
        const double Ri = EARTH_RADIUS + h;
        const double Rs = EARTH_RADIUS;
        double v = std::sqrt(std::max(0.0,
            v0 * v0 + 2.0 * G_CONST * EARTH_MASS * (1.0 / Rs - 1.0 / Ri)));

        // integrate
        double t = 0.0;
        const double dt_fixed = 0.05;
        const double Cabl = in.ablation_coef;

        bool   fragmented = false;
        double burst = -1.0;
        double ms = m;

        for (long step = 0; step < 10000000 && h > 0.0 && ms > 1e-6; ++step) {
            // adaptive step from vertical speed
            double v_vert = v * s;
            if (v_vert <= 0.0) v_vert = 1e-3;
            double dt_alt = std::abs(0.05 * h / v_vert);
            dt_alt = clampd(dt_alt, 0.001, 1.0);
            const double dt = (dt_fixed < dt_alt) ? dt_fixed : dt_alt;

            const double air = rho(h);
            const double drag = 0.5 * in.C_d * air * A * v * v;
            const double a_drag = (ms > 0.0) ? (drag / ms) : 0.0;
            const double g = G_CONST * EARTH_MASS / ((EARTH_RADIUS + h) * (EARTH_RADIUS + h));
            const double a_g_along = g * s;

            const double dv = -(a_drag + a_g_along) * dt;
            const double dm = -Cabl * A * air * std::pow(v, 3.0) * dt;

            v += dv;  if (v < 0.0) v = 0.0;
            ms += dm;  if (ms < 0.0) ms = 0.0;
            h -= v * s * dt; if (h < 0.0) h = 0.0;

            t += dt;

            // fragmentation check (dynamic pressure)
            const double q = 0.5 * air * v * v;
            if (q >= in.strength_pa) {
                fragmented = true;
                burst = h;
                break;
            }

            // stall guard (avoid very long loop)
            if (v < 1.0 && h > 1.0) break;
        }

        // outputs
        r.impact_velocity_m_s = v;
        r.surviving_mass_kg = ms;
        r.time_to_impact_s = t;

        r.kinetic_energy_j = 0.5 * ms * v * v;
        r.tnt_equivalent_tons = r.kinetic_energy_j / JOULES_PER_TON_TNT;

        if (fragmented) {
            r.airburst = true;
            r.burst_altitude_m = burst;
            r.crater_diameter_m = 0.0;
        }
        else {
            r.airburst = false;
            r.burst_altitude_m = -1.0;
            const double transient = 1.8 * std::pow(ms / TARGET_DENSITY, 1.0 / 3.0) * std::pow(v, 0.44);
            r.crater_diameter_m = 1.2 * transient;
        }

        const double Mt = r.tnt_equivalent_tons / 1.0e6;
        if (Mt > 0.0) {
            const double c = std::cbrt(Mt);
            r.damage.radius_1psi_m = 1000.0 * c * 2.5;
            r.damage.radius_5psi_m = r.damage.radius_1psi_m * 0.35;
            r.damage.thermal_ignition_m = 800.0 * c;
        }

        // (no structured bindings to keep MSVC happy on older switches)
        const std::pair<int, const char*> T = tier(r.kinetic_energy_j);
        const int   tn = T.first;
        const char* tnm = T.second;
        r.tier = std::to_string(tn) + " - " + tnm;

        return r;
    }

    double Calculator::gravity_tractor_delta_v(double ms, double d, double T) {
        if (d <= 0.0) return 0.0;
        const double a = G_CONST * ms / (d * d);
        return a * T;
    }

    double Calculator::kinetic_impactor_delta_v(double mi, double vrel, double mt) {
        if (mt <= 0.0) return 0.0;
        return (mi * vrel) / mt;
    }

} // namespace impact
