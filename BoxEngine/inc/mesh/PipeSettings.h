#pragma once

struct PipeSettings
{
    // =================================================
    // PIPE GEOMETRY
    // =================================================

    int sectors = 32;

    float radius = 0.15f;

    float length = 2.0f;

    float wallThickness = 0.02f;

    // =================================================
    // FLANGE SETTINGS
    // =================================================

    bool topFlange = false;

    bool bottomFlange = false;

    float flangeRadius = 0.21f;

    float flangeThickness = 0.05f;
};
