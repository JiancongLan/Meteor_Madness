#pragma once
#include <string>

namespace impact {
    struct DamageRadii {
        double radius_1psi_m = 0.0, radius_5psi_m = 0.0, thermal_ignition_m = 0.0;
    };
    struct MeteorInput {
        std::string name = "MeteorX";
        double altitude_m = 1e7, velocity_m_s = 20000, mass_kg = 0.0,
            diameter_m = 100.0, density_kg_m3 = 3000.0,
            entry_angle_deg = 45.0, C_d = 1.0, ablation_coef = 1e-8, strength_pa = 1e6;
    };
    struct ImpactResult {
        bool airburst = false;
        double burst_altitude_m = -1.0, impact_velocity_m_s = 0.0, surviving_mass_kg = 0.0,
            kinetic_energy_j = 0.0, tnt_equivalent_tons = 0.0, crater_diameter_m = 0.0,
            time_to_impact_s = 0.0;
        DamageRadii damage;
        std::string tier;
    };

    class Calculator {
    public:
        ImpactResult run(const MeteorInput& in) const;
        static double gravity_tractor_delta_v(double spacecraft_mass_kg, double standoff_m, double time_s);
        static double kinetic_impactor_delta_v(double impactor_mass_kg, double rel_speed_m_s, double target_mass_kg);
    };
}
#pragma once
