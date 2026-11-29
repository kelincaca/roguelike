#include <raylib.h>
#include <raymath.h>
#include <random>

#include "gameMain.h"
#include "assetManager.h"
#include "gameMap.h"
#include "helpers.h"
#include "physics.h"
#include "entities/slime.h"
#include "player.h"

struct GameData
{
    GameMap gameMap;
    Camera2D camera;
    Player player;
    Slime slime;
} gameData;

AssetManager assetManager;
void resetRound()
{
    gameData.player = Player{};
    gameData.player.physics.transform.w = 0.6f;
    gameData.player.physics.transform.h = 0.6f;
    gameData.player.physics.teleport({ 5.0f, 4.0f });

    gameData.slime = Slime{};
    gameData.slime.physics.teleport({ 2.0f, 2.0f });

    gameData.camera.target =
        gameData.player.physics.transform.pos;
}

bool initGame()
{
    assetManager.loadAll();

    gameData.gameMap.create(10, 8);

    for (int y = 0; y < gameData.gameMap.h; y++)
    {
        for (int x = 0; x < gameData.gameMap.w; x++)
        {
            bool isWall =
                x == 0 ||
                x == gameData.gameMap.w - 1 ||
                y == 0 ||
                y == gameData.gameMap.h - 1;

            auto& block = gameData.gameMap.getBlockUnsafe(x, y);
            block.type = isWall ? Block::stone : Block::dirt;
        }
    }

    gameData.camera.rotation = 0.0f;
    gameData.camera.zoom = 100.0f;

    gameData.player.physics.teleport({ 5.0f, 4.0f });
    gameData.player.physics.transform.w = 0.6f;
    gameData.player.physics.transform.h = 0.6f;
    gameData.player.health = 100;
    gameData.player.hurtCooldown = 0.0f;

    gameData.slime.physics.teleport({ 2.0f, 2.0f });

    return true;
}

bool updateGame()
{
    float deltaTime = GetFrameTime();

    if (deltaTime > 0.2f)
    {
        deltaTime = 0.2f;
    }

    gameData.camera.offset = {
        GetScreenWidth() / 2.0f,
        GetScreenHeight() / 2.0f
    };

    ClearBackground({ 75, 75, 150, 225 });

    if ((gameData.player.health <= 0 || gameData.slime.health <= 0) &&
        IsKeyPressed(KEY_R))
    {
        resetRound();
    }

    const float PLAYER_SPEED = 10.0f;

    if (gameData.player.health > 0 && gameData.slime.health > 0)
    {
        if (IsKeyDown(KEY_A))
        {
            gameData.player.physics.transform.pos.x -=
                PLAYER_SPEED * deltaTime;
        }

        if (IsKeyDown(KEY_D))
        {
            gameData.player.physics.transform.pos.x +=
                PLAYER_SPEED * deltaTime;
        }

        if (IsKeyDown(KEY_W))
        {
            gameData.player.physics.transform.pos.y -=
                PLAYER_SPEED * deltaTime;
        }

        if (IsKeyDown(KEY_S))
        {
            gameData.player.physics.transform.pos.y +=
                PLAYER_SPEED * deltaTime;
        }

        gameData.player.physics.updateForces(deltaTime);
        gameData.player.physics.resolveConstrains(gameData.gameMap);
        gameData.player.physics.updateFinal();

        std::ranlux24_base rng(std::random_device{}());

        if (gameData.slime.health > 0)
        {
            gameData.slime.update(
                deltaTime,
                rng,
                gameData.player.physics.getPosition()
            );

            gameData.slime.physics.updateForces(deltaTime);
            gameData.slime.physics.resolveConstrains(gameData.gameMap);
            gameData.slime.physics.updateFinal();
        }

        if (IsKeyPressed(KEY_SPACE) && gameData.slime.health > 0)
        {
            bool hit = CheckCollisionCircleRec(
                gameData.player.physics.getPosition(),
                1.2f,
                gameData.slime.physics.transform.getAABB()
            );

            if (hit)
            {
                gameData.slime.health -= 10;

                if (gameData.slime.health < 0)
                {
                    gameData.slime.health = 0;
                }
            }
        }

        gameData.player.hurtCooldown -= deltaTime;

        if (gameData.player.hurtCooldown < 0.0f)
        {
            gameData.player.hurtCooldown = 0.0f;
        }

        if (gameData.slime.health > 0 &&
            gameData.player.hurtCooldown <= 0.0f &&
            gameData.player.physics.transform.intersectTransform(
                gameData.slime.physics.transform))
        {
            gameData.player.health -= 10;

            if (gameData.player.health < 0)
            {
                gameData.player.health = 0;
            }

            gameData.player.hurtCooldown = 0.8f;
        }
    }

    if (gameData.player.health <= 0)
    {
        gameData.player.physics.velocity = {};
        gameData.slime.physics.velocity = {};
    }

    gameData.camera.target =
        gameData.player.physics.transform.pos;

    BeginMode2D(gameData.camera);

    Vector2 topLeftView = GetScreenToWorld2D(
        { 0, 0 },
        gameData.camera
    );

    Vector2 bottomRightView = GetScreenToWorld2D(
        {
            (float)GetScreenWidth(),
            (float)GetScreenHeight()
        },
        gameData.camera
    );

    int startXView = (int)floorf(topLeftView.x - 1);
    int endXView = (int)ceilf(bottomRightView.x + 1);
    int startYView = (int)floorf(topLeftView.y - 1);
    int endYView = (int)ceilf(bottomRightView.y + 1);

    startXView = (int)Clamp(
        (float)startXView, 0.0f,
        (float)(gameData.gameMap.w - 1)
    );
    endXView = (int)Clamp(
        (float)endXView, 0.0f,
        (float)(gameData.gameMap.w - 1)
    );
    startYView = (int)Clamp(
        (float)startYView, 0.0f,
        (float)(gameData.gameMap.h - 1)
    );
    endYView = (int)Clamp(
        (float)endYView, 0.0f,
        (float)(gameData.gameMap.h - 1)
    );

    for (int y = startYView; y <= endYView; y++)
    {
        for (int x = startXView; x <= endXView; x++)
        {
            auto& block = gameData.gameMap.getBlockUnsafe(x, y);

            if (block.type != Block::air)
            {
                DrawTexturePro(
                    assetManager.textures,
                    getTextureAtlas(block.type, 0, 32, 32),
                    { (float)x, (float)y, 1, 1 },
                    { 0, 0 },
                    0.0f,
                    WHITE
                );
            }
        }
    }

    if (gameData.slime.health > 0)
    {
        gameData.slime.render(assetManager);
    }

    Transform2D playerSprite = gameData.player.physics.transform;
    playerSprite.w = 0.6f;
    playerSprite.h = 0.8f;

    DrawTexturePro(
        assetManager.player,
        {
            0, 0,
            (float)assetManager.player.width,
            (float)assetManager.player.height
        },
        playerSprite.getAABB(),
        { 0, 0 },
        0.0f,
        WHITE
    );

    DrawRectangleLinesEx(
        gameData.player.physics.transform.getAABB(),
        0.1f,
        { 20, 101, 250, 120 }
    );

    EndMode2D();

    DrawText(
        TextFormat("HP: %d", gameData.player.health),
        10, 40, 24,
        WHITE
    );

    if (gameData.player.health <= 0)
    {
        const char* message = "YOU DIED - Press R";
        const int fontSize = 40;

        DrawText(
            message,
            (GetScreenWidth() - MeasureText(message, fontSize)) / 2,
            (GetScreenHeight() - fontSize) / 2,
            fontSize,
            RED
        );
    }

    else if (gameData.slime.health <= 0)
    {
        const char* message = "YOU WIN - Press R";
        const int fontSize = 40;

        DrawText(
            message,
            (GetScreenWidth() - MeasureText(message, fontSize)) / 2,
            (GetScreenHeight() - fontSize) / 2,
            fontSize,
            GREEN
        );
    }

    DrawFPS(10, 10);

    return true;
}

void closeGame()
{
}