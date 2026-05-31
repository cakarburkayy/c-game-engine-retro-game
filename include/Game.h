#ifndef GAME_H
#define GAME_H

#include "raylib.h"
#include "GameState.h"
#include "Player.h"
#include "PlayerClass.h"
#include "Weapon.h"
#include "Enemy.h"
#include "Boss.h"
#include "Dungeon.h"
#include "SkillSystem.h"
#include "ParticleSystem.h"
#include <vector>
#include <memory>

// Forward declaration
struct Room;

// Projectile for ranged weapons
struct Projectile {
    Vector3 position;
    Vector3 direction;
    float speed;
    int damage;
    float lifetime;
    bool active;
    bool isEnemy;  // true if shot by enemy
    Color color;
    
    Projectile() : speed(0), damage(0), lifetime(0), active(false), isEnemy(false) {
        position = {0, 0, 0};
        direction = {0, 0, 0};
        color = YELLOW;
    }
};

// Pickup types
enum class PickupType {
    SOUL_SHARD,
    HEALTH,
    AMMO
};

// Pickup item dropped by enemies
struct Pickup {
    Vector3 position;
    PickupType type;
    int amount;
    float lifetime;
    bool active;
    float bobOffset;  // For floating animation
    
    Pickup() : type(PickupType::SOUL_SHARD), amount(0), lifetime(10.0f), active(true), bobOffset(0) {
        position = {0, 0, 0};
    }
};

class Game {
private:
    GameState currentState;
    std::unique_ptr<Player> player;
    std::vector<std::unique_ptr<Weapon>> weapons;
    int currentWeaponIndex;
    
    // Dungeon
    std::unique_ptr<Dungeon> dungeon;
    int currentStage;
    Room* lastVisitedRoom; // Track room changes for enemy spawning
    
    // Enemies
    std::vector<std::unique_ptr<Enemy>> enemies;
    
    // Projectiles
    std::vector<Projectile> projectiles;
    
    // Pickups
    std::vector<Pickup> pickups;
    
    // Boss
    std::unique_ptr<Boss> currentBoss;
    bool bossDefeated;
    
    // Skill System
    std::unique_ptr<SkillSystem> skillSystem;
    
    // Particle System
    std::unique_ptr<ParticleSystem> particleSystem;
    
    // Camera
    Camera3D camera;
    float mouseSensitivity;
    
    // Game settings
    float masterVolume;
    float musicVolume;
    float sfxVolume;
    
    // Debug
    bool godMode;
    bool noclip;
    
    // Statistics
    float runStartTime;
    int enemiesKilled;
    int roomsCleared;
    std::string lastKilledBy;
    
    void initializeCamera();
    void updateCamera(float deltaTime);
    void handleInput(float deltaTime);
    void updateGameplay(float deltaTime);
    void updateEnemies(float deltaTime);
    void updateProjectiles(float deltaTime);
    void spawnProjectile(const Vector3& pos, const Vector3& dir, int damage);
    void spawnEnemyProjectile(const Vector3& pos, const Vector3& dir, int damage);
    void updatePickups(float deltaTime);
    void spawnPickup(const Vector3& pos, PickupType type, int amount);
    void updateEnemyAI(float deltaTime);
    void checkCollisions();
    void spawnEnemiesForCurrentRoom();
    void checkRoomClearing();
    void renderGameplay();
    void renderWeaponView();
    void renderProjectiles();
    void renderPickups();
    void renderUI();
    void renderDungeon();
    void renderSkillMenu();
    void renderMinimap();
    void renderMainMenu();
    void renderClassSelection();
    void renderDeathScreen();
    void renderVictoryScreen();
    void renderSettingsMenu();
    void renderCredits();
    
    void handleDeath(const std::string& killedBy);
    void handleVictory();
    void restartRun();
    void returnToMainMenu();
    
public:
    Game();
    ~Game();
    
    void initialize();
    void update(float deltaTime);
    void render();
    void shutdown();
    
    void setState(GameState state) { currentState = state; }
    GameState getState() const { return currentState; }
    
    void startNewRun(PlayerClass playerClass);
    void pauseGame();
    void resumeGame();
};

#endif // GAME_H

