#include"player.h"

#include <raylib.h>

void Player::update(float deltaTime)
{
    if (health <= 0)
    {
        return;
    }

    const float PLAYER_SPEED = 10.0f;

    if (IsKeyDown(KEY_A))
    {
        physics.transform.pos.x -= PLAYER_SPEED * deltaTime;
    }

    if (IsKeyDown(KEY_D))
    {
        physics.transform.pos.x += PLAYER_SPEED * deltaTime;
    }

    if (IsKeyDown(KEY_W))
    {
        physics.transform.pos.y -= PLAYER_SPEED * deltaTime;
    }

    if (IsKeyDown(KEY_S))
    {
        physics.transform.pos.y += PLAYER_SPEED * deltaTime;
    }
}

void Player::takeDamage(int damage)
{
    if (health <= 0 || hurtCooldown > 0.0f || damage <= 0)
    {
        return;
    }

    health -= damage;

    if (health < 0)
    {
        health = 0;
    }

    hurtCooldown = 0.8f;
}