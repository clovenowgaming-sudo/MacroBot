#pragma once
#include <imgui-cocos.hpp>

class GUI {
public:
    static auto* get() {
        static GUI* instance = new GUI();
        return instance;
    }

    bool visible = false;

    void renderStatePanel();
    void renderSpeedPanel();
    void renderTrajectoryPanel();
    void renderReplayPanel();

    void renderer();
    void setup();
};
