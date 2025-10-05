#pragma once
#include "ImpactCalc.hpp"

namespace impact {

    struct SceneData {
        MeteorInput  in;
        ImpactResult out;
        bool         dirty = true;
    };

    class Scene {
    public:
        void enter();        
        void handleInputs(); 
        void updateAndDraw();

    private:
        SceneData  data_;
        Calculator calc_;
    };

} 
