// Scene.cpp
#include "Scene.hpp"

static SceneState gSceneState;     
SceneState& scene::state() { return gSceneState; }
