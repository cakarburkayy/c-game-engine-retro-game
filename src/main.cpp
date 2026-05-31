#include "raylib.h"
#include "Logger.h"
#include "Config.h"
#include "Game.h"
#include "Input.h"
#include "PlayerClass.h"
#include <iostream>

int main() {
    // Initialize logger
    Logger* logger = Logger::getInstance();
    logger->info("=== Vis Soldat v0.1.0 ===");
    logger->info("Initializing game...");
    
    // Initialize window
    InitWindow(Config::DEFAULT_WIDTH, Config::DEFAULT_HEIGHT, Config::WINDOW_TITLE);
    SetTargetFPS(Config::TARGET_FPS);
    SetExitKey(0); // Disable ESC to exit (we'll handle it in game)
    
    if (!IsWindowReady()) {
        logger->error("Failed to initialize window!");
        Logger::destroyInstance();
        return -1;
    }
    
    logger->info("Window initialized successfully");
    logger->info("Resolution: " + std::to_string(Config::DEFAULT_WIDTH) + "x" + std::to_string(Config::DEFAULT_HEIGHT));
    
    // Initialize game
    Game game;
    game.initialize();
    
    // Game starts at main menu
    
    // Main game loop
    float deltaTime = 0.0f;
    while (!WindowShouldClose()) {
        deltaTime = GetFrameTime();
        
        game.update(deltaTime);
        
        BeginDrawing();
        game.render();
        EndDrawing();
    }
    
    // Cleanup
    game.shutdown();
    logger->info("Shutting down...");
    CloseWindow();
    Logger::destroyInstance();
    
    return 0;
}

