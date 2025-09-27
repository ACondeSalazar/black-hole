#pragma once

#include "raylib.h"

struct GameObject{

    Vector3 position = {0.0f,0.0f,0.0f};
    float scale = 1.0f;

    Model model;
    Texture texture;
    
    GameObject(const char * modelFilename, const char * textureFilename, Vector3 i_position = {0.0f,0.0f,0.0f}, float i_scale = 1.0f) : position(i_position), scale(i_scale) {

        model = LoadModel(modelFilename);
        texture = LoadTexture(textureFilename);
        model.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texture;

    }
};


struct Planet{

};