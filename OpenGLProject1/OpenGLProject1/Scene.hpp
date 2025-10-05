// Scene.hpp
#pragma once

enum class SceneID { SolarSystem, Map2D, Calculator };

struct SceneState { SceneID current = SceneID::SolarSystem; };

namespace scene {
    // Implemented in Scene.cpp
    SceneState& state();

    inline bool is(SceneID s) { return state().current == s; }
    inline void set(SceneID s) { state().current = s; }
}
#pragma once
