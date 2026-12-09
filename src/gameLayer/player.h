#pragma once

#include <physics.h>


struct Player
{
    PhysicalEntity physics;
    int health = 100;
    float hurtCooldown = 0.0f;

    void update(float deltaTime);

    void takeDamage(int damage);
};