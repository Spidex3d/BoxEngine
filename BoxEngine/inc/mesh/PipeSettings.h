#pragma once

enum class PipeType
{
    Straight,
    Bend45,
    Bend90
};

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

    // =================================================
    // PIPE TYPE
    // =================================================

    PipeType type = PipeType::Straight;
    //PipeType type = PipeType::Bend90;
    //PipeType type = PipeType::Bend45;

    // =================================================
    // BEND SETTINGS
    // =================================================

    float bendRadius = 0.40f;

    int bendSegments = 16;
};
