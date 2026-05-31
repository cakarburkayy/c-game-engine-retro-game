#include "Game.h"
#include "Input.h"
#include "Config.h"
#include "Logger.h"
#include "raymath.h"
#include <cmath>
#include <algorithm>
#include <random>
#include <ctime>

// Helper function to get enemy name
static std::string getEnemyName(EnemyType type) {
    switch (type) {
        case EnemyType::ZEBANI: return "Zebani";
        case EnemyType::SMALL_DJINN: return "Small Djinn";
        case EnemyType::IFRIT: return "Ifrit";
        case EnemyType::MINOTAUR: return "Minotaur";
        case EnemyType::WITCH: return "Witch";
        default: return "Unknown";
    }
}

// Helper functions for Vector3 operations (using Raylib's Vector3)
// Helper functions for Vector3 operations (using Raylib's Vector3)
static float Vector3LengthSquared(const Vector3& v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

static float Vector3DistanceSquared(const Vector3& v1, const Vector3& v2) {
    float dx = v1.x - v2.x;
    float dy = v1.y - v2.y;
    float dz = v1.z - v2.z;
    return dx * dx + dy * dy + dz * dz;
}

Game::Game() : currentState(GameState::MAIN_MENU), currentWeaponIndex(0),
               currentStage(1), lastVisitedRoom(nullptr),
               bossDefeated(false),
               mouseSensitivity(Config::DEFAULT_MOUSE_SENSITIVITY),
               masterVolume(Config::Audio::MASTER_VOLUME),
               musicVolume(Config::Audio::MUSIC_VOLUME),
               sfxVolume(Config::Audio::SFX_VOLUME),
               runStartTime(0.0f),
               enemiesKilled(0), roomsCleared(0),
               godMode(false), noclip(false) {
    dungeon = std::make_unique<Dungeon>();
    skillSystem = std::make_unique<SkillSystem>();
    particleSystem = std::make_unique<ParticleSystem>();
}

Game::~Game() {
}

void Game::initialize() {
    LOG_INFO("Initializing game systems...");
    initializeCamera();
    LOG_INFO("Game initialized successfully");
}

void Game::initializeCamera() {
    camera.position = (Vector3){ 0.0f, 2.0f, 0.0f };
    camera.target = (Vector3){ 0.0f, 2.0f, 1.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = Config::DEFAULT_FOV;
    camera.projection = CAMERA_PERSPECTIVE;
}

void Game::updateCamera(float deltaTime) {
    if (!player || currentState != GameState::PLAYING) return;
    
    Vector2 mouseDelta = Input::getMouseDelta();
    
    // Update player rotation - Doom-style responsive mouse look
    // mouseSensitivity is typically 0.5-2.0, multiply directly for responsive feel
    float lookSpeed = mouseSensitivity * 0.3f;  // Balanced for FPS gameplay
    player->setYaw(player->getYaw() + mouseDelta.x * lookSpeed);
    player->setPitch(player->getPitch() - mouseDelta.y * lookSpeed);
    
    // Clamp pitch to prevent camera flip
    if (player->getPitch() > 85.0f) player->setPitch(85.0f);
    if (player->getPitch() < -85.0f) player->setPitch(-85.0f);
    
    // Update camera based on player position and rotation
    ::Vector3 pos = player->getPosition();
    float yawRad = player->getYaw() * DEG2RAD;
    float pitchRad = player->getPitch() * DEG2RAD;
    
    camera.position = (Vector3){ pos.x, pos.y + 1.6f, pos.z };
    
    ::Vector3 forward;
    forward.x = cosf(yawRad) * cosf(pitchRad);
    forward.y = sinf(pitchRad);
    forward.z = sinf(yawRad) * cosf(pitchRad);
    
    camera.target = (Vector3){
        camera.position.x + forward.x,
        camera.position.y + forward.y,
        camera.position.z + forward.z
    };
}

void Game::handleInput(float deltaTime) {
    if (currentState != GameState::PLAYING) return;
    if (!player) return;
    
    // Debug controls
    if (Input::debugGodMode()) {
        godMode = !godMode;
        LOG_INFO(godMode ? "God mode enabled" : "God mode disabled");
    }
    
    if (Input::debugNoclip()) {
        noclip = !noclip;
        LOG_INFO(noclip ? "Noclip enabled" : "Noclip disabled");
    }
    
    // Movement - Doom-style FPS controls
    // Must match camera forward direction for consistent feel
    Vector3 moveDirection = {0, 0, 0};
    float yawRad = player->getYaw() * DEG2RAD;
    
    // Forward vector - same as camera (cos for X, sin for Z)
    float forwardX = cosf(yawRad);
    float forwardZ = sinf(yawRad);
    
    // Right vector - perpendicular to forward (90 degrees counter-clockwise for correct left/right)
    float rightX = -sinf(yawRad);
    float rightZ = cosf(yawRad);
    
    // W = Forward (ileri)
    if (Input::isMovingForward()) {
        moveDirection.x += forwardX;
        moveDirection.z += forwardZ;
    }
    // S = Backward (geri)
    if (Input::isMovingBackward()) {
        moveDirection.x -= forwardX;
        moveDirection.z -= forwardZ;
    }
    // A = Left (sol)
    if (Input::isMovingLeft()) {
        moveDirection.x -= rightX;
        moveDirection.z -= rightZ;
    }
    // D = Right (sağ)
    if (Input::isMovingRight()) {
        moveDirection.x += rightX;
        moveDirection.z += rightZ;
    }
    
    float moveLenSq = moveDirection.x * moveDirection.x + moveDirection.y * moveDirection.y + moveDirection.z * moveDirection.z;
    if (moveLenSq > 0.1f) {
        player->move(moveDirection, deltaTime);
    }
    
    // Jump
    if (Input::isJumping()) {
        player->jump();
    }
    
    // Dash
    if (Input::isDashing() && moveLenSq > 0.1f) {
        player->dash(moveDirection);
    }
    
    // Weapon switching
    if (Input::switchToWeapon1() && weapons.size() > 0) {
        currentWeaponIndex = 0;
    }
    if (Input::switchToWeapon2() && weapons.size() > 1) {
        currentWeaponIndex = 1;
    }
    if (Input::switchToWeapon3() && weapons.size() > 2) {
        currentWeaponIndex = 2;
    }
    
    // Combat - Doom-style attack system with visible projectiles
    if (Input::isPrimaryAttackPressed()) {
        if (currentWeaponIndex < weapons.size()) {
            Weapon* weapon = weapons[currentWeaponIndex].get();
            if (weapon->canFire()) {
                weapon->fire();
                
                // Calculate attack direction from player view (must match camera!)
                float yawRad = player->getYaw() * DEG2RAD;
                float pitchRad = player->getPitch() * DEG2RAD;
                Vector3 attackDir = {
                    cosf(yawRad) * cosf(pitchRad),  // Same as camera forward
                    sinf(pitchRad),
                    sinf(yawRad) * cosf(pitchRad)
                };
                
                // Normalize attack direction
                float len = sqrtf(attackDir.x * attackDir.x + attackDir.y * attackDir.y + attackDir.z * attackDir.z);
                if (len > 0.01f) {
                    attackDir.x /= len;
                    attackDir.y /= len;
                    attackDir.z /= len;
                }
                
                Vector3 playerPos = player->getPosition();
                playerPos.y += 1.6f;  // Eye height
                
                int weaponDamage = static_cast<int>(weapon->getDamage());
                
                if (weapon->getType() == WeaponType::MELEE) {
                    // Melee - instant hit in front of player
                    player->performMeleeAttack();
                    weaponDamage = player->getMeleeDamage();
                    float meleeRange = weapon->getRange();
                    
                    // Check all enemies in melee range
                    for (auto& enemy : enemies) {
                        if (!enemy->getIsAlive()) continue;
                        
                        Vector3 enemyPos = enemy->getPosition();
                        enemyPos.y += 1.0f;
                        
                        Vector3 toEnemy = Vector3Subtract(enemyPos, playerPos);
                        float distToEnemy = Vector3Length(toEnemy);
                        
                        if (distToEnemy > meleeRange) continue;
                        
                        // Wide cone for melee (60 degrees)
                        Vector3 toEnemyNorm = Vector3Normalize(toEnemy);
                        float dot = attackDir.x * toEnemyNorm.x + attackDir.y * toEnemyNorm.y + attackDir.z * toEnemyNorm.z;
                        
                        if (dot > 0.5f) {
                            enemy->takeDamage(weaponDamage);
                            if (particleSystem) {
                                particleSystem->spawnBloodParticles(enemyPos, 8);
                            }
                        }
                    }
                    
                    // Check boss for melee
                    if (currentBoss && currentBoss->getIsAlive() && !currentBoss->getIsInIntro()) {
                        Vector3 bossPos = currentBoss->getPosition();
                        bossPos.y += 2.0f;
                        
                        Vector3 toBoss = Vector3Subtract(bossPos, playerPos);
                        float distToBoss = Vector3Length(toBoss);
                        
                        if (distToBoss <= meleeRange) {
                            Vector3 toBossNorm = Vector3Normalize(toBoss);
                            float dot = attackDir.x * toBossNorm.x + attackDir.y * toBossNorm.y + attackDir.z * toBossNorm.z;
                            
                            if (dot > 0.5f) {
                                currentBoss->takeDamage(weaponDamage);
                                if (particleSystem) {
                                    particleSystem->spawnBloodParticles(bossPos, 10);
                                }
                            }
                        }
                    }
                } else {
                    // Ranged weapons - spawn visible projectile
                    // Spawn slightly in front of player
                    Vector3 spawnPos = {
                        playerPos.x + attackDir.x * 0.5f,
                        playerPos.y + attackDir.y * 0.5f,
                        playerPos.z + attackDir.z * 0.5f
                    };
                    
                    spawnProjectile(spawnPos, attackDir, weaponDamage);
                }
            }
        }
    }
    
    if (Input::isReloading()) {
        if (currentWeaponIndex < weapons.size()) {
            Weapon* weapon = weapons[currentWeaponIndex].get();
            if (weapon->canReload()) {
                weapon->startReload();
            }
        }
    }
    
    // Abilities
    if (Input::useAbilityQ()) {
        player->useQAbility();
    }
    if (Input::useAbilityE()) {
        player->useEAbility();
    }
    
    // Skill Menu
    if (Input::openSkillMenu()) {
        if (currentState == GameState::PLAYING) {
            currentState = GameState::SKILL_MENU;
            EnableCursor();
        } else if (currentState == GameState::SKILL_MENU) {
            currentState = GameState::PLAYING;
            DisableCursor();
        }
    }
    
    // Pause
    if (Input::pauseGame()) {
        pauseGame();
    }
}

void Game::updateGameplay(float deltaTime) {
    if (!player) return;
    
    player->update(deltaTime);
    
    // Check if player died
    if (player->getCurrentHP() <= 0) {
        handleDeath("Enemy");
        return;
    }
    
    // Update weapons
    for (auto& weapon : weapons) {
        weapon->update(deltaTime);
    }
    
    // Check if player entered a new room
    if (dungeon) {
        Room* currentRoom = dungeon->getRoomAt(player->getPosition());
        if (currentRoom && currentRoom != lastVisitedRoom) {
            lastVisitedRoom = currentRoom;
            
            // Check if this is boss room
            Vector3 bossRoomPos = dungeon->getBossRoomPosition();
            bool isBossRoom = (Vector3DistanceSquared(currentRoom->position, bossRoomPos) < 100.0f);
            
            if (isBossRoom && currentBoss && currentBoss->getIsInIntro()) {
                // Boss intro will be handled by Boss class
            } else if (!currentRoom->isCleared && !isBossRoom) {
                spawnEnemiesForCurrentRoom();
            }
        }
    }
    
    // Update enemies
    updateEnemies(deltaTime);
    
    // Update enemy AI (shooting)
    updateEnemyAI(deltaTime);
    
    // Update projectiles
    updateProjectiles(deltaTime);
    
    // Update pickups
    updatePickups(deltaTime);
    
    // Check collisions
    checkCollisions();
    
    // Check room clearing
    checkRoomClearing();
}

void Game::updateEnemies(float deltaTime) {
    if (!player) return;
    
    Vector3 playerPos = player->getPosition();
    
    for (auto& enemy : enemies) {
        if (!enemy->getIsAlive()) continue;
        
        enemy->moveTowards(playerPos, deltaTime);
        enemy->update(deltaTime);
        
        // Check if enemy can attack
        if (enemy->canAttack() && enemy->isInRange(playerPos)) {
            enemy->attack();
            if (!godMode) {
                player->takeDamage(enemy->getDamage());
            }
        }
    }
    
    // Remove dead enemies and give rewards
    for (auto it = enemies.begin(); it != enemies.end();) {
        if (!(*it)->getIsAlive()) {
            // Spawn blood particles
            if (particleSystem) {
                ::Vector3 enemyPos = (*it)->getPosition();
                particleSystem->spawnBloodParticles(enemyPos, Config::Effects::BLOOD_PARTICLE_COUNT);
            }
            
            // Increment kill counter
            enemiesKilled++;
            
            // Give XP
            int xpAmount = Config::XP::WEAK_ENEMY_XP;
            if ((*it)->getIsElite()) {
                xpAmount = Config::XP::ELITE_ENEMY_XP;
            }
            int oldLevel = player->getLevel();
            player->addXP(xpAmount);
            
            // Check for level up
            if (player->getLevel() > oldLevel && particleSystem) {
                ::Vector3 playerPos = player->getPosition();
                particleSystem->spawnLevelUpEffect(playerPos);
            }
            
            // Spawn pickups at enemy position
            {
                ::Vector3 enemyPos = (*it)->getPosition();
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_real_distribution<float> dropChance(0.0f, 1.0f);
                
                // Always drop soul shards
                std::uniform_int_distribution<int> shardAmount(
                    Config::Drops::SOUL_SHARD_MIN,
                    (*it)->getIsElite() ? Config::Drops::SOUL_SHARD_MAX_STRONG : Config::Drops::SOUL_SHARD_MAX_WEAK
                );
                int shards = shardAmount(gen);
                spawnPickup(enemyPos, PickupType::SOUL_SHARD, shards);
                
                // Chance to drop health
                if (dropChance(gen) < Config::Drops::HEALTH_DROP_CHANCE) {
                    Vector3 healthPos = {enemyPos.x + 1.0f, enemyPos.y, enemyPos.z};
                    spawnPickup(healthPos, PickupType::HEALTH, Config::Drops::HEALTH_PICKUP_AMOUNT);
                }
                
                // Chance to drop ammo
                if (dropChance(gen) < Config::Drops::AMMO_DROP_CHANCE) {
                    Vector3 ammoPos = {enemyPos.x - 1.0f, enemyPos.y, enemyPos.z};
                    spawnPickup(ammoPos, PickupType::AMMO, 20);
                }
            }
            
            it = enemies.erase(it);
        } else {
            ++it;
        }
    }
    
    // Update boss
    if (currentBoss) {
        if (!currentBoss->getIsAlive()) {
            bossDefeated = true;
            LOG_INFO("Boss defeated! Stage " + std::to_string(currentStage) + " completed!");
            // Give XP and key fragment
            player->addXP(Config::XP::BOSS_XP * Config::XP::BOSS_XP_MULTIPLIER);
            
            // Spawn blood particles for boss death
            if (particleSystem) {
                ::Vector3 bossPos = currentBoss->getPosition();
                particleSystem->spawnBloodParticles(bossPos, Config::Effects::BLOOD_PARTICLE_COUNT * 3);
            }
            
            currentBoss.reset();
        } else {
            currentBoss->moveTowards(playerPos, deltaTime);
            currentBoss->update(deltaTime);
            
            // Boss attack
            if (currentBoss->canAttack() && currentBoss->isInRange(playerPos)) {
                currentBoss->attack();
                if (!godMode) {
                    player->takeDamage(currentBoss->getDamage());
                }
            }
        }
    }
}

void Game::spawnEnemiesForCurrentRoom() {
    if (!dungeon || !player) return;
    
    Room* currentRoom = dungeon->getRoomAt(player->getPosition());
    if (!currentRoom || currentRoom->isCleared) return;
    
    // Don't spawn if enemies already exist in this room
    bool enemiesExist = false;
    for (const auto& enemy : enemies) {
        if (enemy->getIsAlive()) {
            ::Vector3 enemyPos = enemy->getPosition();
            if (dungeon->isPositionInRoom(enemyPos, *currentRoom)) {
                enemiesExist = true;
                break;
            }
        }
    }
    if (enemiesExist) return;
    
    // Spawn enemies based on room spawn points
    for (const auto& spawnPoint : currentRoom->enemySpawnPoints) {
        // Random enemy type based on stage
        EnemyType enemyType = EnemyType::ZEBANI;
        
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dis(0, 4);
        
        int typeRoll = dis(gen);
        if (currentStage == 1) {
            // Stage 1: Only Zebani and Small Djinn
            enemyType = (typeRoll < 3) ? EnemyType::ZEBANI : EnemyType::SMALL_DJINN;
        } else if (currentStage == 2) {
            // Stage 2: Add Ifrit
            if (typeRoll < 2) enemyType = EnemyType::ZEBANI;
            else if (typeRoll < 4) enemyType = EnemyType::SMALL_DJINN;
            else enemyType = EnemyType::IFRIT;
        } else {
            // Stage 3: All enemy types
            switch (typeRoll) {
                case 0: enemyType = EnemyType::ZEBANI; break;
                case 1: enemyType = EnemyType::SMALL_DJINN; break;
                case 2: enemyType = EnemyType::IFRIT; break;
                case 3: enemyType = EnemyType::MINOTAUR; break;
                case 4: enemyType = EnemyType::WITCH; break;
            }
        }
        
        std::uniform_int_distribution<> eliteDis(0, 9);
        bool isElite = (eliteDis(gen) < 2); // 20% chance for elite
        
        enemies.push_back(std::make_unique<Enemy>(enemyType, spawnPoint, isElite));
    }
}

void Game::checkRoomClearing() {
    if (!dungeon || !player) return;
    
    Room* currentRoom = dungeon->getRoomAt(player->getPosition());
    if (!currentRoom || currentRoom->isCleared) return;
    
    // Check if this is the boss room
    Vector3 bossRoomPos = dungeon->getBossRoomPosition();
    bool isBossRoom = (Vector3DistanceSquared(currentRoom->position, bossRoomPos) < 100.0f);
    
    if (isBossRoom) {
        // Boss room is cleared when boss is defeated
        if (bossDefeated) {
            currentRoom->isCleared = true;
            roomsCleared++;
            LOG_INFO("Boss room cleared!");
            
            // Check if all stages completed
            if (currentStage >= 3) {
                handleVictory();
            } else {
                // Advance to next stage
                currentStage++;
                dungeon->generate(currentStage);
                Vector3 startPos = dungeon->getStartPosition();
                player->setPosition(startPos);
                
                // Spawn new boss
                Vector3 bossRoomPos = dungeon->getBossRoomPosition();
                BossType bossType = (currentStage == 2) ? BossType::STAGE2_BOSS : BossType::STAGE3_BOSS;
                currentBoss = std::make_unique<Boss>(bossType, bossRoomPos);
                bossDefeated = false;
                
                // Clear enemies and reset room tracking
                enemies.clear();
                lastVisitedRoom = nullptr;
                
                // Spawn enemies for new starting room
                Room* newStartRoom = dungeon->getRoomAt(startPos);
                if (newStartRoom) {
                    lastVisitedRoom = newStartRoom;
                    if (!newStartRoom->isCleared) {
                        spawnEnemiesForCurrentRoom();
                    }
                }
            }
        }
        return;
    }
    
    // Check if all enemies in room are dead
    bool allEnemiesDead = true;
    for (const auto& enemy : enemies) {
        if (enemy->getIsAlive()) {
            Vector3 enemyPos = enemy->getPosition();
            if (dungeon->isPositionInRoom(enemyPos, *currentRoom)) {
                allEnemiesDead = false;
                break;
            }
        }
    }
    
    if (allEnemiesDead) {
        currentRoom->isCleared = true;
        LOG_INFO("Room cleared!");
        // Doors will unlock automatically (handled in rendering)
    }
}

void Game::updateProjectiles(float deltaTime) {
    for (auto& proj : projectiles) {
        if (!proj.active) continue;
        
        // Move projectile
        proj.position.x += proj.direction.x * proj.speed * deltaTime;
        proj.position.y += proj.direction.y * proj.speed * deltaTime;
        proj.position.z += proj.direction.z * proj.speed * deltaTime;
        
        // Decrease lifetime
        proj.lifetime -= deltaTime;
        if (proj.lifetime <= 0.0f) {
            proj.active = false;
            continue;
        }
        
        if (proj.isEnemy) {
            // Enemy projectile - check collision with player
            if (player) {
                Vector3 playerPos = player->getPosition();
                playerPos.y += 1.0f;
                
                float dist = Vector3Distance(proj.position, playerPos);
                if (dist < 1.0f) {
                    if (!godMode) {
                        player->takeDamage(proj.damage);
                    }
                    proj.active = false;
                    
                    if (particleSystem) {
                        particleSystem->spawnBloodParticles(playerPos, 5);
                    }
                }
            }
        } else {
            // Player projectile - check collision with enemies
            for (auto& enemy : enemies) {
                if (!enemy->getIsAlive()) continue;
                
                Vector3 enemyPos = enemy->getPosition();
                enemyPos.y += 1.0f;
                
                float dist = Vector3Distance(proj.position, enemyPos);
                if (dist < 1.5f) {
                    enemy->takeDamage(proj.damage);
                    proj.active = false;
                    
                    if (particleSystem) {
                        particleSystem->spawnBloodParticles(enemyPos, 5);
                    }
                    break;
                }
            }
            
            // Check collision with boss
            if (proj.active && currentBoss && currentBoss->getIsAlive() && !currentBoss->getIsInIntro()) {
                Vector3 bossPos = currentBoss->getPosition();
                bossPos.y += 2.0f;
                
                float dist = Vector3Distance(proj.position, bossPos);
                if (dist < 2.5f) {
                    currentBoss->takeDamage(proj.damage);
                    proj.active = false;
                    
                    if (particleSystem) {
                        particleSystem->spawnBloodParticles(bossPos, 8);
                    }
                }
            }
        }
    }
    
    // Remove inactive projectiles
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(),
            [](const Projectile& p) { return !p.active; }),
        projectiles.end()
    );
}

void Game::spawnProjectile(const Vector3& pos, const Vector3& dir, int damage) {
    Projectile proj;
    proj.position = pos;
    proj.direction = dir;
    proj.speed = Config::Combat::PROJECTILE_SPEED;
    proj.damage = damage;
    proj.lifetime = 3.0f;
    proj.active = true;
    proj.isEnemy = false;
    proj.color = YELLOW;
    projectiles.push_back(proj);
}

void Game::spawnEnemyProjectile(const Vector3& pos, const Vector3& dir, int damage) {
    Projectile proj;
    proj.position = pos;
    proj.direction = dir;
    proj.speed = Config::Combat::PROJECTILE_SPEED * 0.6f;  // Enemy projectiles are slower
    proj.damage = damage;
    proj.lifetime = 4.0f;
    proj.active = true;
    proj.isEnemy = true;
    proj.color = RED;
    projectiles.push_back(proj);
}

void Game::updatePickups(float deltaTime) {
    if (!player) return;
    
    Vector3 playerPos = player->getPosition();
    
    for (auto& pickup : pickups) {
        if (!pickup.active) continue;
        
        // Update floating animation
        pickup.bobOffset += deltaTime * 3.0f;
        
        // Decrease lifetime
        pickup.lifetime -= deltaTime;
        if (pickup.lifetime <= 0.0f) {
            pickup.active = false;
            continue;
        }
        
        // Check if player is close enough to pick up
        float dist = Vector3Distance(pickup.position, playerPos);
        if (dist < 2.0f) {
            // Collect pickup
            switch (pickup.type) {
                case PickupType::SOUL_SHARD:
                    player->addSoulShards(pickup.amount);
                    LOG_INFO("Collected " + std::to_string(pickup.amount) + " soul shards!");
                    break;
                case PickupType::HEALTH:
                    player->heal(pickup.amount);
                    LOG_INFO("Collected health: +" + std::to_string(pickup.amount));
                    break;
                case PickupType::AMMO:
                    if (currentWeaponIndex < weapons.size()) {
                        weapons[currentWeaponIndex]->addAmmo(pickup.amount);
                    }
                    LOG_INFO("Collected ammo: +" + std::to_string(pickup.amount));
                    break;
            }
            pickup.active = false;
        }
    }
    
    // Remove inactive pickups
    pickups.erase(
        std::remove_if(pickups.begin(), pickups.end(),
            [](const Pickup& p) { return !p.active; }),
        pickups.end()
    );
}

void Game::spawnPickup(const Vector3& pos, PickupType type, int amount) {
    Pickup pickup;
    pickup.position = pos;
    pickup.position.y = 0.5f;  // Float above ground
    pickup.type = type;
    pickup.amount = amount;
    pickup.lifetime = 30.0f;  // 30 seconds
    pickup.active = true;
    pickup.bobOffset = static_cast<float>(rand() % 100) / 10.0f;
    pickups.push_back(pickup);
}

void Game::updateEnemyAI(float deltaTime) {
    if (!player) return;
    
    Vector3 playerPos = player->getPosition();
    
    for (auto& enemy : enemies) {
        if (!enemy->getIsAlive()) continue;
        
        Vector3 enemyPos = enemy->getPosition();
        float distToPlayer = Vector3Distance(enemyPos, playerPos);
        
        // Check if enemy can shoot
        if (enemy->canAttack() && distToPlayer < Config::Enemy::RANGED_ATTACK_RANGE) {
            // Calculate direction to player
            Vector3 toPlayer = {
                playerPos.x - enemyPos.x,
                (playerPos.y + 1.0f) - (enemyPos.y + 1.0f),
                playerPos.z - enemyPos.z
            };
            
            float len = sqrtf(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y + toPlayer.z * toPlayer.z);
            if (len > 0.1f) {
                toPlayer.x /= len;
                toPlayer.y /= len;
                toPlayer.z /= len;
                
                // Spawn enemy projectile
                Vector3 spawnPos = {
                    enemyPos.x + toPlayer.x * 0.5f,
                    enemyPos.y + 1.2f,
                    enemyPos.z + toPlayer.z * 0.5f
                };
                
                spawnEnemyProjectile(spawnPos, toPlayer, enemy->getDamage());
                enemy->attack();
            }
        }
    }
    
    // Boss shooting
    if (currentBoss && currentBoss->getIsAlive() && !currentBoss->getIsInIntro()) {
        Vector3 bossPos = currentBoss->getPosition();
        float distToPlayer = Vector3Distance(bossPos, playerPos);
        
        if (currentBoss->canAttack() && distToPlayer < Config::Enemy::RANGED_ATTACK_RANGE * 2) {
            Vector3 toPlayer = {
                playerPos.x - bossPos.x,
                (playerPos.y + 1.0f) - (bossPos.y + 2.0f),
                playerPos.z - bossPos.z
            };
            
            float len = sqrtf(toPlayer.x * toPlayer.x + toPlayer.y * toPlayer.y + toPlayer.z * toPlayer.z);
            if (len > 0.1f) {
                toPlayer.x /= len;
                toPlayer.y /= len;
                toPlayer.z /= len;
                
                Vector3 spawnPos = {
                    bossPos.x + toPlayer.x * 1.5f,
                    bossPos.y + 2.5f,
                    bossPos.z + toPlayer.z * 1.5f
                };
                
                spawnEnemyProjectile(spawnPos, toPlayer, currentBoss->getDamage());
                currentBoss->attack();
            }
        }
    }
}

void Game::checkCollisions() {
    if (!player) return;
    
    Vector3 playerPos = player->getPosition();
    float playerRadius = 0.5f;
    
    // Check collision with enemies
    for (auto& enemy : enemies) {
        if (!enemy->getIsAlive()) continue;
        
        Vector3 enemyPos = enemy->getPosition();
        float enemyRadius = 1.0f;
        
        float dist = Vector3Distance(playerPos, enemyPos);
        float minDist = playerRadius + enemyRadius;
        
        if (dist < minDist && dist > 0.01f) {
            // Push player away from enemy
            Vector3 pushDir = {
                playerPos.x - enemyPos.x,
                0,
                playerPos.z - enemyPos.z
            };
            
            float pushLen = sqrtf(pushDir.x * pushDir.x + pushDir.z * pushDir.z);
            if (pushLen > 0.01f) {
                pushDir.x /= pushLen;
                pushDir.z /= pushLen;
                
                float pushAmount = minDist - dist;
                Vector3 newPos = {
                    playerPos.x + pushDir.x * pushAmount,
                    playerPos.y,
                    playerPos.z + pushDir.z * pushAmount
                };
                player->setPosition(newPos);
                
                // Deal contact damage if close
                if (!godMode && enemy->canAttack()) {
                    player->takeDamage(enemy->getDamage() / 2);
                    enemy->attack();
                }
            }
        }
    }
    
    // Check collision with boss
    if (currentBoss && currentBoss->getIsAlive() && !currentBoss->getIsInIntro()) {
        Vector3 bossPos = currentBoss->getPosition();
        float bossRadius = 2.5f;
        
        float dist = Vector3Distance(playerPos, bossPos);
        float minDist = playerRadius + bossRadius;
        
        if (dist < minDist && dist > 0.01f) {
            Vector3 pushDir = {
                playerPos.x - bossPos.x,
                0,
                playerPos.z - bossPos.z
            };
            
            float pushLen = sqrtf(pushDir.x * pushDir.x + pushDir.z * pushDir.z);
            if (pushLen > 0.01f) {
                pushDir.x /= pushLen;
                pushDir.z /= pushLen;
                
                float pushAmount = minDist - dist;
                Vector3 newPos = {
                    playerPos.x + pushDir.x * pushAmount,
                    playerPos.y,
                    playerPos.z + pushDir.z * pushAmount
                };
                player->setPosition(newPos);
            }
        }
    }
}

void Game::renderPickups() {
    float time = static_cast<float>(GetTime());
    
    for (const auto& pickup : pickups) {
        if (!pickup.active) continue;
        
        // Floating animation
        float bobHeight = sinf(time * 3.0f + pickup.bobOffset) * 0.2f;
        Vector3 drawPos = pickup.position;
        drawPos.y += bobHeight + 0.5f;
        
        // Draw based on type
        Color pickupColor;
        float size = 0.4f;
        
        switch (pickup.type) {
            case PickupType::SOUL_SHARD:
                pickupColor = PURPLE;
                DrawSphere(drawPos, size, pickupColor);
                // Glow effect
                DrawSphere(drawPos, size * 1.3f, Fade(pickupColor, 0.3f));
                break;
            case PickupType::HEALTH:
                pickupColor = GREEN;
                DrawCube(drawPos, size, size, size, pickupColor);
                // Cross on top
                DrawCube((Vector3){drawPos.x, drawPos.y + 0.3f, drawPos.z}, size * 0.3f, size * 0.8f, size * 0.3f, WHITE);
                DrawCube((Vector3){drawPos.x, drawPos.y + 0.3f, drawPos.z}, size * 0.8f, size * 0.3f, size * 0.3f, WHITE);
                break;
            case PickupType::AMMO:
                pickupColor = ORANGE;
                DrawCube(drawPos, size * 0.5f, size * 1.2f, size * 0.5f, pickupColor);
                break;
        }
    }
}

void Game::renderProjectiles() {
    for (const auto& proj : projectiles) {
        if (!proj.active) continue;
        
        // Draw projectile - different colors for player vs enemy
        float size = proj.isEnemy ? 0.25f : 0.15f;
        DrawSphere(proj.position, size, proj.color);
        
        // Glow effect
        DrawSphere(proj.position, size * 1.5f, Fade(proj.color, 0.3f));
        
        // Draw trail
        Vector3 trailEnd = {
            proj.position.x - proj.direction.x * 0.8f,
            proj.position.y - proj.direction.y * 0.8f,
            proj.position.z - proj.direction.z * 0.8f
        };
        Color trailColor = proj.isEnemy ? MAROON : ORANGE;
        DrawLine3D(proj.position, trailEnd, trailColor);
    }
}

void Game::renderWeaponView() {
    if (!player || currentWeaponIndex >= weapons.size()) return;
    
    Weapon* weapon = weapons[currentWeaponIndex].get();
    
    // Draw weapon in 2D overlay (bottom right of screen)
    int screenW = GetScreenWidth();
    int screenH = GetScreenHeight();
    
    // Weapon position (bottom center-right)
    int weaponX = screenW - 200;
    int weaponY = screenH - 150;
    
    // Draw weapon based on type
    Color weaponColor = DARKGRAY;
    const char* weaponName = "FIST";
    
    switch (weapon->getType()) {
        case WeaponType::MELEE:
            weaponColor = BROWN;
            weaponName = "MELEE";
            // Draw fist/sword shape
            DrawRectangle(weaponX, weaponY, 80, 120, weaponColor);
            DrawRectangle(weaponX + 20, weaponY - 40, 40, 50, GRAY);
            break;
        case WeaponType::MID_RANGE:
            weaponColor = DARKBLUE;
            weaponName = "SHOTGUN";
            // Draw shotgun shape
            DrawRectangle(weaponX - 20, weaponY + 40, 140, 30, weaponColor);
            DrawRectangle(weaponX + 40, weaponY, 60, 50, DARKGRAY);
            DrawRectangle(weaponX + 80, weaponY + 20, 40, 80, BROWN);
            break;
        case WeaponType::LONG_RANGE:
            weaponColor = DARKGREEN;
            weaponName = "RIFLE";
            // Draw rifle shape
            DrawRectangle(weaponX - 40, weaponY + 30, 180, 25, weaponColor);
            DrawRectangle(weaponX + 50, weaponY, 50, 40, DARKGRAY);
            DrawRectangle(weaponX + 100, weaponY + 10, 40, 90, BROWN);
            break;
    }
    
    // Weapon name
    DrawText(weaponName, weaponX, weaponY + 130, 20, WHITE);
    
    // Reload indicator
    if (weapon->getIsReloading()) {
        float progress = weapon->getReloadProgress();
        DrawRectangle(weaponX, weaponY + 155, 100, 10, DARKGRAY);
        DrawRectangle(weaponX, weaponY + 155, (int)(100 * progress), 10, GREEN);
        DrawText("RELOADING", weaponX, weaponY + 170, 14, YELLOW);
    }
}

void Game::renderGameplay() {
    BeginMode3D(camera);
    
    renderDungeon();
    
    // Draw enemies
    for (const auto& enemy : enemies) {
        if (!enemy->getIsAlive()) continue;
        
        ::Vector3 pos = enemy->getPosition();
        Color enemyColor = RED;
        if (enemy->getIsElite()) {
            enemyColor = PURPLE;
        }
        
        DrawCube((Vector3){ pos.x, pos.y + 1.0f, pos.z }, 1.0f, 2.0f, 1.0f, enemyColor);
    }
    
    // Draw boss
    if (currentBoss && currentBoss->getIsAlive()) {
        ::Vector3 bossPos = currentBoss->getPosition();
        Color bossColor = DARKPURPLE;
        if (currentBoss->getPhase() == 3) {
            bossColor = MAROON; // Enrage phase
        } else if (currentBoss->getPhase() == 2) {
            bossColor = PURPLE; // Phase 2
        }
        
        // Boss is larger
        DrawCube((Vector3){ bossPos.x, bossPos.y + 2.0f, bossPos.z }, 3.0f, 4.0f, 3.0f, bossColor);
    }
    
    // Render projectiles
    renderProjectiles();
    
    // Render pickups
    renderPickups();
    
    // Render particles
    if (particleSystem) {
        particleSystem->render();
    }
    
    EndMode3D();
    
    // Render weapon view (2D overlay)
    renderWeaponView();
}

void Game::renderDungeon() {
    if (!dungeon) return;
    
    // Draw rooms
    for (const auto& room : dungeon->getRooms()) {
        Color roomColor = room.isCleared ? GREEN : GRAY;
        
        // Draw room floor as a flat cube
        DrawCube((Vector3){ room.position.x, -0.1f, room.position.z }, 
                 room.width, 0.2f, room.depth, roomColor);
        
        // Draw room walls (simplified as lines)
        float halfWidth = room.width / 2.0f;
        float halfDepth = room.depth / 2.0f;
        float wallHeight = 5.0f;
        
        // Draw wall corners
        DrawLine3D((Vector3){ room.position.x - halfWidth, 0, room.position.z - halfDepth },
                   (Vector3){ room.position.x - halfWidth, wallHeight, room.position.z - halfDepth }, DARKGRAY);
        DrawLine3D((Vector3){ room.position.x + halfWidth, 0, room.position.z - halfDepth },
                   (Vector3){ room.position.x + halfWidth, wallHeight, room.position.z - halfDepth }, DARKGRAY);
        DrawLine3D((Vector3){ room.position.x - halfWidth, 0, room.position.z + halfDepth },
                   (Vector3){ room.position.x - halfWidth, wallHeight, room.position.z + halfDepth }, DARKGRAY);
        DrawLine3D((Vector3){ room.position.x + halfWidth, 0, room.position.z + halfDepth },
                   (Vector3){ room.position.x + halfWidth, wallHeight, room.position.z + halfDepth }, DARKGRAY);
    }
    
    // Draw corridors
    for (const auto& corridor : dungeon->getCorridors()) {
        DrawLine3D((Vector3){ corridor.start.x, 0.1f, corridor.start.z },
                   (Vector3){ corridor.end.x, 0.1f, corridor.end.z }, DARKGRAY);
    }
}

void Game::renderUI() {
    if (!player) return;
    
    // Health bar
    int barWidth = 200;
    int barHeight = 20;
    int x = 20;
    int y = GetScreenHeight() - 60;
    
    // Health background
    DrawRectangle(x, y, barWidth, barHeight, DARKGRAY);
    // Health fill
    float healthPercent = static_cast<float>(player->getCurrentHP()) / player->getMaxHP();
    DrawRectangle(x, y, static_cast<int>(barWidth * healthPercent), barHeight, RED);
    // Health text
    DrawText(TextFormat("HP: %d/%d", player->getCurrentHP(), player->getMaxHP()),
             x + 5, y + 2, 14, WHITE);
    
    // Armor bar
    y -= 25;
    DrawRectangle(x, y, barWidth, barHeight, DARKGRAY);
    float armorPercent = static_cast<float>(player->getCurrentArmor()) / player->getMaxArmor();
    DrawRectangle(x, y, static_cast<int>(barWidth * armorPercent), barHeight, BLUE);
    DrawText(TextFormat("Armor: %d/%d", player->getCurrentArmor(), player->getMaxArmor()),
             x + 5, y + 2, 14, WHITE);
    
    // Ammo counter
    if (currentWeaponIndex < weapons.size()) {
        Weapon* weapon = weapons[currentWeaponIndex].get();
        if (weapon->getType() != WeaponType::MELEE) {
            int ammoX = GetScreenWidth() - 150;
            int ammoY = GetScreenHeight() - 40;
            DrawText(TextFormat("Ammo: %d/%d", weapon->getCurrentAmmo(), weapon->getMaxAmmo()),
                     ammoX, ammoY, 20, WHITE);
        }
    }
    
    // Boss health bar
    if (currentBoss && currentBoss->getIsAlive()) {
        int bossBarWidth = GetScreenWidth() - 200;
        int bossBarHeight = 30;
        int bossBarX = 100;
        int bossBarY = 50;
        
        // Boss health background
        DrawRectangle(bossBarX, bossBarY, bossBarWidth, bossBarHeight, DARKGRAY);
        
        // Boss health fill
        float bossHealthPercent = static_cast<float>(currentBoss->getCurrentHP()) / currentBoss->getMaxHP();
        DrawRectangle(bossBarX, bossBarY, static_cast<int>(bossBarWidth * bossHealthPercent), bossBarHeight, DARKPURPLE);
        
        // Boss health text
        DrawText(TextFormat("BOSS HP: %d/%d [Phase %d]", 
                           currentBoss->getCurrentHP(), currentBoss->getMaxHP(), currentBoss->getPhase()),
                 bossBarX + 10, bossBarY + 5, 18, WHITE);
    }
    
    // Crosshair
    int centerX = GetScreenWidth() / 2;
    int centerY = GetScreenHeight() / 2;
    DrawCircle(centerX, centerY, 2, WHITE);
    DrawCircleLines(centerX, centerY, 10, WHITE);
    
    // Soul Shards display
    {
        int shardX = GetScreenWidth() - 200;
        int shardY = 20;
        DrawText(TextFormat("Soul Shards: %d", player->getSoulShards()),
                 shardX, shardY, 20, PURPLE);
    }
    
    // Level and XP display
    int levelX = 20;
    int levelY = 20;
    DrawText(TextFormat("Level: %d", player->getLevel()),
             levelX, levelY, 20, WHITE);
    DrawText(TextFormat("XP: %d / %d", player->getCurrentXP(), player->getXPToNextLevel()),
             levelX, levelY + 25, 16, GRAY);
    
    // Ability indicators (bottom left)
    int abilityX = 20;
    int abilityY = GetScreenHeight() - 120;
    
    // Q Ability
    Color qColor = player->canUseQAbility() ? GREEN : DARKGRAY;
    if (player->isQAbilityActive()) qColor = YELLOW;
    DrawRectangle(abilityX, abilityY, 60, 60, qColor);
    DrawRectangleLines(abilityX, abilityY, 60, 60, WHITE);
    DrawText("Q", abilityX + 22, abilityY + 15, 30, WHITE);
    if (!player->canUseQAbility() && !player->isQAbilityActive()) {
        DrawText(TextFormat("%.0f", player->getQAbilityCooldown()), 
                 abilityX + 15, abilityY + 65, 16, GRAY);
    }
    if (player->isQAbilityActive()) {
        DrawText("ACTIVE!", abilityX, abilityY - 20, 14, YELLOW);
    }
    
    // E Ability
    Color eColor = player->canUseEAbility() ? GREEN : DARKGRAY;
    if (player->isEAbilityActive()) eColor = ORANGE;
    DrawRectangle(abilityX + 70, abilityY, 60, 60, eColor);
    DrawRectangleLines(abilityX + 70, abilityY, 60, 60, WHITE);
    DrawText("E", abilityX + 92, abilityY + 15, 30, WHITE);
    if (!player->canUseEAbility() && !player->isEAbilityActive()) {
        DrawText(TextFormat("%.0f", player->getEAbilityCooldown()), 
                 abilityX + 85, abilityY + 65, 16, GRAY);
    }
    if (player->isEAbilityActive()) {
        DrawText("ACTIVE!", abilityX + 70, abilityY - 20, 14, ORANGE);
    }
    
    // Controls hint
    DrawText("Q/E: Abilities | SPACE: Jump | SHIFT: Dash | R: Reload", 
             abilityX + 150, abilityY + 20, 16, GRAY);
    
    // Minimap
    renderMinimap();
}

void Game::renderSkillMenu() {
    if (!skillSystem || !player) return;
    
    // Dark overlay
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.7f));
    
    // Menu background
    int menuWidth = 600;
    int menuHeight = 500;
    int menuX = (GetScreenWidth() - menuWidth) / 2;
    int menuY = (GetScreenHeight() - menuHeight) / 2;
    
    DrawRectangle(menuX, menuY, menuWidth, menuHeight, DARKGRAY);
    DrawRectangleLines(menuX, menuY, menuWidth, menuHeight, WHITE);
    
    // Title
    DrawText("SKILL MENU", menuX + 200, menuY + 20, 30, WHITE);
    DrawText("Press TAB to close", menuX + 180, menuY + 50, 16, GRAY);
    
    // Soul Shards
    DrawText(TextFormat("Soul Shards: %d", skillSystem->getSoulShards()),
             menuX + 20, menuY + 80, 24, YELLOW);
    
    // Skills list
    int yOffset = menuY + 120;
    const auto& skills = skillSystem->getSkills();
    
    for (size_t i = 0; i < skills.size(); i++) {
        const auto& skill = skills[i];
        int skillY = yOffset + static_cast<int>(i * 80);
        
        // Skill background
        Color skillBg = (skill.currentLevel >= skill.maxLevel) ? DARKGREEN : GRAY;
        DrawRectangle(menuX + 20, skillY, menuWidth - 40, 70, skillBg);
        DrawRectangleLines(menuX + 20, skillY, menuWidth - 40, 70, WHITE);
        
        // Skill name and level
        DrawText(skill.name.c_str(), menuX + 30, skillY + 10, 20, WHITE);
        DrawText(TextFormat("Level: %d/%d", skill.currentLevel, skill.maxLevel),
                 menuX + 30, skillY + 35, 16, LIGHTGRAY);
        
        // Description
        DrawText(skill.description.c_str(), menuX + 250, skillY + 10, 14, GRAY);
        
        // Upgrade button
        if (skill.canUpgrade()) {
            int cost = skill.getUpgradeCost();
            Color buttonColor = (skillSystem->getSoulShards() >= cost) ? GREEN : RED;
            DrawRectangle(menuX + menuWidth - 150, skillY + 20, 120, 30, buttonColor);
            DrawText(TextFormat("Upgrade (%d)", cost),
                     menuX + menuWidth - 140, skillY + 27, 14, WHITE);
            
            // Check mouse click
            Vector2 mousePos = GetMousePosition();
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                mousePos.x >= menuX + menuWidth - 150 &&
                mousePos.x <= menuX + menuWidth - 30 &&
                mousePos.y >= skillY + 20 &&
                mousePos.y <= skillY + 50) {
                skillSystem->upgradeSkill(static_cast<int>(i), player.get());
            }
        } else {
            DrawText("MAX LEVEL", menuX + menuWidth - 140, skillY + 27, 14, YELLOW);
        }
    }
}

void Game::renderMinimap() {
    if (!dungeon || !player) return;
    
    int minimapSize = Config::UI::MINIMAP_SIZE;
    int minimapX = GetScreenWidth() - minimapSize - 20;
    int minimapY = 20;
    
    // Minimap background
    DrawRectangle(minimapX, minimapY, minimapSize, minimapSize, Fade(BLACK, 0.7f));
    DrawRectangleLines(minimapX, minimapY, minimapSize, minimapSize, WHITE);
    
    // Calculate scale to fit all rooms
    float minX = 0, maxX = 0, minZ = 0, maxZ = 0;
    bool first = true;
    
    for (const auto& room : dungeon->getRooms()) {
        if (first) {
            minX = maxX = room.position.x;
            minZ = maxZ = room.position.z;
            first = false;
        } else {
            minX = std::min(minX, room.position.x);
            maxX = std::max(maxX, room.position.x);
            minZ = std::min(minZ, room.position.z);
            maxZ = std::max(maxZ, room.position.z);
        }
    }
    
    float scaleX = (maxX - minX > 0) ? (minimapSize - 20) / (maxX - minX) : 1.0f;
    float scaleZ = (maxZ - minZ > 0) ? (minimapSize - 20) / (maxZ - minZ) : 1.0f;
    float scale = std::min(scaleX, scaleZ);
    
    // Draw rooms
    for (const auto& room : dungeon->getRooms()) {
        int roomX = minimapX + 10 + static_cast<int>((room.position.x - minX) * scale);
        int roomZ = minimapY + 10 + static_cast<int>((room.position.z - minZ) * scale);
        int roomW = static_cast<int>(room.width * scale * 0.1f);
        int roomH = static_cast<int>(room.depth * scale * 0.1f);
        
        if (roomW < 2) roomW = 2;
        if (roomH < 2) roomH = 2;
        
        Color roomColor = room.isCleared ? GREEN : GRAY;
        DrawRectangle(roomX - roomW/2, roomZ - roomH/2, roomW, roomH, roomColor);
    }
    
    // Draw player
    ::Vector3 playerPos = player->getPosition();
    int playerX = minimapX + 10 + static_cast<int>((playerPos.x - minX) * scale);
    int playerZ = minimapY + 10 + static_cast<int>((playerPos.z - minZ) * scale);
    DrawCircle(playerX, playerZ, 3, GREEN);
    
    // Draw enemies
    for (const auto& enemy : enemies) {
        if (!enemy->getIsAlive()) continue;
        ::Vector3 enemyPos = enemy->getPosition();
        int enemyX = minimapX + 10 + static_cast<int>((enemyPos.x - minX) * scale);
        int enemyZ = minimapY + 10 + static_cast<int>((enemyPos.z - minZ) * scale);
        DrawCircle(enemyX, enemyZ, 2, RED);
    }
    
    // Draw boss
    if (currentBoss && currentBoss->getIsAlive()) {
        ::Vector3 bossPos = currentBoss->getPosition();
        int bossX = minimapX + 10 + static_cast<int>((bossPos.x - minX) * scale);
        int bossZ = minimapY + 10 + static_cast<int>((bossPos.z - minZ) * scale);
        DrawCircle(bossX, bossZ, 4, PURPLE);
    }
}

void Game::update(float deltaTime) {
    Vector2 mousePos = GetMousePosition();
    bool mouseClicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    int centerX = GetScreenWidth() / 2;
    int centerY = GetScreenHeight() / 2;
    
    switch (currentState) {
        case GameState::MAIN_MENU:
            {
                // Handle main menu input - keyboard
                if (IsKeyPressed(KEY_ENTER)) {
                    currentState = GameState::CLASS_SELECTION;
                }
                if (IsKeyPressed(KEY_S)) {
                    currentState = GameState::SETTINGS;
                }
                if (IsKeyPressed(KEY_C)) {
                    currentState = GameState::CREDITS;
                }
                
                // Mouse click support for menu
                if (mouseClicked) {
                    int menuY = centerY;
                    // Start Run button
                    if (mousePos.x >= centerX - 150 && mousePos.x <= centerX + 200 &&
                        mousePos.y >= menuY && mousePos.y <= menuY + 35) {
                        currentState = GameState::CLASS_SELECTION;
                    }
                    // Settings button
                    if (mousePos.x >= centerX - 150 && mousePos.x <= centerX + 150 &&
                        mousePos.y >= menuY + 50 && mousePos.y <= menuY + 85) {
                        currentState = GameState::SETTINGS;
                    }
                    // Credits button
                    if (mousePos.x >= centerX - 150 && mousePos.x <= centerX + 150 &&
                        mousePos.y >= menuY + 100 && mousePos.y <= menuY + 135) {
                        currentState = GameState::CREDITS;
                    }
                }
            }
            break;
        case GameState::CLASS_SELECTION:
            {
                // Keyboard support
                if (IsKeyPressed(KEY_ONE)) {
                    startNewRun(PlayerClass::BERSERKER);
                } else if (IsKeyPressed(KEY_TWO)) {
                    startNewRun(PlayerClass::HUNTER);
                } else if (IsKeyPressed(KEY_THREE)) {
                    startNewRun(PlayerClass::TANK);
                } else if (IsKeyPressed(KEY_ESCAPE)) {
                    currentState = GameState::MAIN_MENU;
                }
                
                // Mouse click support for class cards
                if (mouseClicked) {
                    int cardWidth = 300;
                    int cardHeight = 400;
                    int cardSpacing = 50;
                    int startX = (GetScreenWidth() - (cardWidth * 3 + cardSpacing * 2)) / 2;
                    int cardY = 150;
                    
                    // Berserker card
                    if (mousePos.x >= startX && mousePos.x <= startX + cardWidth &&
                        mousePos.y >= cardY && mousePos.y <= cardY + cardHeight) {
                        startNewRun(PlayerClass::BERSERKER);
                    }
                    // Hunter card
                    int hunterX = startX + cardWidth + cardSpacing;
                    if (mousePos.x >= hunterX && mousePos.x <= hunterX + cardWidth &&
                        mousePos.y >= cardY && mousePos.y <= cardY + cardHeight) {
                        startNewRun(PlayerClass::HUNTER);
                    }
                    // Tank card
                    int tankX = startX + (cardWidth + cardSpacing) * 2;
                    if (mousePos.x >= tankX && mousePos.x <= tankX + cardWidth &&
                        mousePos.y >= cardY && mousePos.y <= cardY + cardHeight) {
                        startNewRun(PlayerClass::TANK);
                    }
                }
            }
            break;
        case GameState::PLAYING:
            updateCamera(deltaTime);
            handleInput(deltaTime);
            updateGameplay(deltaTime);
            break;
        case GameState::SKILL_MENU:
            // Only handle input for closing menu
            if (Input::openSkillMenu()) {
                currentState = GameState::PLAYING;
                DisableCursor();
            }
            break;
        case GameState::PAUSED:
            if (Input::pauseGame()) {
                resumeGame();
            }
            if (IsKeyPressed(KEY_R)) {
                // Abandon run
                returnToMainMenu();
            }
            break;
        case GameState::DEATH_SCREEN:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                restartRun();
            } else if (IsKeyPressed(KEY_ESCAPE)) {
                returnToMainMenu();
            }
            break;
        case GameState::VICTORY_SCREEN:
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                returnToMainMenu();
            }
            break;
        case GameState::SETTINGS:
            if (IsKeyPressed(KEY_ESCAPE)) {
                currentState = GameState::MAIN_MENU;
            }
            break;
        case GameState::CREDITS:
            if (IsKeyPressed(KEY_ESCAPE)) {
                currentState = GameState::MAIN_MENU;
            }
            break;
        default:
            break;
    }
}

void Game::render() {
    switch (currentState) {
        case GameState::MAIN_MENU:
            renderMainMenu();
            break;
        case GameState::CLASS_SELECTION:
            renderClassSelection();
            break;
        case GameState::PLAYING:
            ClearBackground(BLACK);
            renderGameplay();
            renderUI();
            break;
        case GameState::PAUSED:
            renderGameplay();
            renderUI();
            // Pause overlay
            DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f));
            DrawText("PAUSED", GetScreenWidth()/2 - 100, GetScreenHeight()/2 - 60, 40, WHITE);
            DrawText("Press ESC to Resume", GetScreenWidth()/2 - 150, GetScreenHeight()/2 - 20, 20, GRAY);
            DrawText("Press R to Abandon Run", GetScreenWidth()/2 - 150, GetScreenHeight()/2 + 10, 20, GRAY);
            break;
        case GameState::SKILL_MENU:
            renderGameplay();
            renderUI();
            renderSkillMenu();
            break;
        case GameState::DEATH_SCREEN:
            renderDeathScreen();
            break;
        case GameState::VICTORY_SCREEN:
            renderVictoryScreen();
            break;
        case GameState::SETTINGS:
            renderSettingsMenu();
            break;
        case GameState::CREDITS:
            renderCredits();
            break;
        default:
            ClearBackground(BLACK);
            break;
    }
}

void Game::shutdown() {
    player.reset();
    weapons.clear();
    LOG_INFO("Game shutdown complete");
}

void Game::startNewRun(PlayerClass playerClass) {
    LOG_INFO("Starting new run with class: " + std::to_string(static_cast<int>(playerClass)));
    
    currentStage = 1;
    
    // Reset skill system
    if (skillSystem) {
        skillSystem->reset();
    }
    
    // Generate dungeon
    dungeon->generate(currentStage);
    
    // Initialize player at dungeon start
    player = std::make_unique<Player>(playerClass);
    Vector3 startPos = dungeon->getStartPosition();
    player->setPosition(startPos);
    
    // Initialize weapons
    weapons.clear();
    weapons.push_back(std::make_unique<Weapon>(WeaponType::MELEE));
    weapons.push_back(std::make_unique<Weapon>(WeaponType::MID_RANGE));
    weapons.push_back(std::make_unique<Weapon>(WeaponType::LONG_RANGE));
    currentWeaponIndex = 0;
    
    // Clear enemies and boss
    enemies.clear();
    currentBoss.reset();
    bossDefeated = false;
    lastVisitedRoom = nullptr;
    
    // Clear particles
    if (particleSystem) {
        particleSystem->clear();
    }
    
    // Spawn enemies for starting room
    Room* startRoom = dungeon->getRoomAt(startPos);
    if (startRoom) {
        lastVisitedRoom = startRoom;
        if (!startRoom->isCleared) {
            spawnEnemiesForCurrentRoom();
        }
    }
    
    // Spawn boss in boss room
    Vector3 bossRoomPos = dungeon->getBossRoomPosition();
    BossType bossType = BossType::STAGE1_BOSS;
    if (currentStage == 2) {
        bossType = BossType::STAGE2_BOSS;
    } else if (currentStage == 3) {
        bossType = BossType::STAGE3_BOSS;
    }
    currentBoss = std::make_unique<Boss>(bossType, bossRoomPos);
    
    currentState = GameState::PLAYING;
    DisableCursor();
    
    // Reset statistics
    runStartTime = static_cast<float>(GetTime());
    enemiesKilled = 0;
    roomsCleared = 0;
}

void Game::handleDeath(const std::string& killedBy) {
    lastKilledBy = killedBy;
    currentState = GameState::DEATH_SCREEN;
    EnableCursor();
    LOG_INFO("Player died. Killed by: " + killedBy);
}

void Game::handleVictory() {
    currentState = GameState::VICTORY_SCREEN;
    EnableCursor();
    LOG_INFO("Player completed all stages!");
}

void Game::restartRun() {
    if (player) {
        PlayerClass playerClass = player->getClass();
        startNewRun(playerClass);
    }
}

void Game::returnToMainMenu() {
    currentState = GameState::MAIN_MENU;
    player.reset();
    enemies.clear();
    currentBoss.reset();
    weapons.clear();
    if (particleSystem) {
        particleSystem->clear();
    }
    EnableCursor();
}

void Game::renderMainMenu() {
    ClearBackground(BLACK);
    
    int centerX = GetScreenWidth() / 2;
    int centerY = GetScreenHeight() / 2;
    Vector2 mousePos = GetMousePosition();
    
    // Title
    DrawText("VIS SOLDAT", centerX - 200, 100, 80, RED);
    DrawText("A Roguelike Dungeon Crawler", centerX - 180, 200, 24, GRAY);
    
    // Menu buttons with hover effect
    int menuY = centerY;
    int buttonW = 350;
    int buttonH = 40;
    int buttonX = centerX - 150;
    
    // Start Run button
    bool hoverStart = (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonW &&
                       mousePos.y >= menuY && mousePos.y <= menuY + buttonH);
    DrawRectangle(buttonX - 10, menuY - 5, buttonW, buttonH, hoverStart ? DARKGRAY : Fade(DARKGRAY, 0.3f));
    DrawText("START RUN", buttonX, menuY, 30, hoverStart ? YELLOW : WHITE);
    
    // Settings button
    bool hoverSettings = (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonW &&
                          mousePos.y >= menuY + 50 && mousePos.y <= menuY + 50 + buttonH);
    DrawRectangle(buttonX - 10, menuY + 45, buttonW, buttonH, hoverSettings ? DARKGRAY : Fade(DARKGRAY, 0.3f));
    DrawText("SETTINGS", buttonX, menuY + 50, 30, hoverSettings ? YELLOW : WHITE);
    
    // Credits button
    bool hoverCredits = (mousePos.x >= buttonX && mousePos.x <= buttonX + buttonW &&
                         mousePos.y >= menuY + 100 && mousePos.y <= menuY + 100 + buttonH);
    DrawRectangle(buttonX - 10, menuY + 95, buttonW, buttonH, hoverCredits ? DARKGRAY : Fade(DARKGRAY, 0.3f));
    DrawText("CREDITS", buttonX, menuY + 100, 30, hoverCredits ? YELLOW : WHITE);
    
    // Quit text
    DrawText("Press ESC to Quit", buttonX, menuY + 160, 20, GRAY);
    
    // Instructions
    DrawText("Click or use keyboard", centerX - 100, GetScreenHeight() - 70, 16, GRAY);
    
    // Version
    DrawText("v0.1.0 Alpha", centerX - 60, GetScreenHeight() - 40, 16, DARKGRAY);
}

void Game::renderClassSelection() {
    ClearBackground(BLACK);
    
    int centerX = GetScreenWidth() / 2;
    Vector2 mousePos = GetMousePosition();
    
    // Title
    DrawText("SELECT YOUR CLASS", centerX - 200, 50, 40, WHITE);
    DrawText("Click a class card or press 1, 2, 3", centerX - 180, 100, 20, GRAY);
    
    int cardWidth = 300;
    int cardHeight = 400;
    int cardSpacing = 50;
    int startX = (GetScreenWidth() - (cardWidth * 3 + cardSpacing * 2)) / 2;
    int cardY = 150;
    
    // Berserker
    int berserkerX = startX;
    bool hoverBerserker = (mousePos.x >= berserkerX && mousePos.x <= berserkerX + cardWidth &&
                           mousePos.y >= cardY && mousePos.y <= cardY + cardHeight);
    Color berserkerColor = hoverBerserker ? RED : MAROON;
    DrawRectangle(berserkerX, cardY, cardWidth, cardHeight, berserkerColor);
    DrawRectangleLines(berserkerX, cardY, cardWidth, cardHeight, hoverBerserker ? YELLOW : WHITE);
    DrawText("BERSERKER", berserkerX + 80, cardY + 20, 30, WHITE);
    DrawText(hoverBerserker ? "CLICK TO SELECT" : "Press 1 or Click", berserkerX + 55, cardY + 60, 20, YELLOW);
    DrawText("HP: 100", berserkerX + 20, cardY + 100, 20, WHITE);
    DrawText("Armor: 0", berserkerX + 20, cardY + 130, 20, WHITE);
    DrawText("Speed: 120%", berserkerX + 20, cardY + 160, 20, WHITE);
    DrawText("Melee Damage: 40", berserkerX + 20, cardY + 190, 20, WHITE);
    DrawText("Balanced fighter", berserkerX + 20, cardY + 250, 18, GRAY);
    DrawText("Q: Blood Rage", berserkerX + 20, cardY + 280, 16, LIGHTGRAY);
    DrawText("E: Ground Slam", berserkerX + 20, cardY + 300, 16, LIGHTGRAY);
    
    // Hunter
    int hunterX = startX + cardWidth + cardSpacing;
    bool hoverHunter = (mousePos.x >= hunterX && mousePos.x <= hunterX + cardWidth &&
                        mousePos.y >= cardY && mousePos.y <= cardY + cardHeight);
    Color hunterColor = hoverHunter ? GREEN : DARKGREEN;
    DrawRectangle(hunterX, cardY, cardWidth, cardHeight, hunterColor);
    DrawRectangleLines(hunterX, cardY, cardWidth, cardHeight, hoverHunter ? YELLOW : WHITE);
    DrawText("HUNTER", hunterX + 100, cardY + 20, 30, WHITE);
    DrawText(hoverHunter ? "CLICK TO SELECT" : "Press 2 or Click", hunterX + 55, cardY + 60, 20, YELLOW);
    DrawText("HP: 80", hunterX + 20, cardY + 100, 20, WHITE);
    DrawText("Armor: 25", hunterX + 20, cardY + 130, 20, WHITE);
    DrawText("Speed: 130%", hunterX + 20, cardY + 160, 20, WHITE);
    DrawText("Ranged Specialist", hunterX + 20, cardY + 190, 20, WHITE);
    DrawText("Fast and agile", hunterX + 20, cardY + 250, 18, GRAY);
    DrawText("Q: Deadly Focus", hunterX + 20, cardY + 280, 16, LIGHTGRAY);
    DrawText("E: Frost Trap", hunterX + 20, cardY + 300, 16, LIGHTGRAY);
    
    // Tank
    int tankX = startX + (cardWidth + cardSpacing) * 2;
    bool hoverTank = (mousePos.x >= tankX && mousePos.x <= tankX + cardWidth &&
                      mousePos.y >= cardY && mousePos.y <= cardY + cardHeight);
    Color tankColor = hoverTank ? BLUE : DARKBLUE;
    DrawRectangle(tankX, cardY, cardWidth, cardHeight, tankColor);
    DrawRectangleLines(tankX, cardY, cardWidth, cardHeight, hoverTank ? YELLOW : WHITE);
    DrawText("TANK", tankX + 120, cardY + 20, 30, WHITE);
    DrawText(hoverTank ? "CLICK TO SELECT" : "Press 3 or Click", tankX + 55, cardY + 60, 20, YELLOW);
    DrawText("HP: 150", tankX + 20, cardY + 100, 20, WHITE);
    DrawText("Armor: 100", tankX + 20, cardY + 130, 20, WHITE);
    DrawText("Speed: 90%", tankX + 20, cardY + 160, 20, WHITE);
    DrawText("High Defense", tankX + 20, cardY + 190, 20, WHITE);
    DrawText("Slow but durable", tankX + 20, cardY + 250, 18, GRAY);
    DrawText("Q: Iron Will", tankX + 20, cardY + 280, 16, LIGHTGRAY);
    DrawText("E: War Cry", tankX + 20, cardY + 300, 16, LIGHTGRAY);
    
    // Back
    DrawText("Press ESC to go back", centerX - 120, GetScreenHeight() - 50, 20, GRAY);
}

void Game::renderDeathScreen() {
    ClearBackground(BLACK);
    
    int centerX = GetScreenWidth() / 2;
    int centerY = GetScreenHeight() / 2;
    
    // Death message
    DrawText("YOU DIED", centerX - 150, centerY - 150, 60, RED);
    
    if (!lastKilledBy.empty()) {
        DrawText(TextFormat("Killed by: %s", lastKilledBy.c_str()), 
                 centerX - 150, centerY - 80, 30, WHITE);
    }
    
    // Statistics
    float runTime = GetTime() - runStartTime;
    int minutes = static_cast<int>(runTime) / 60;
    int seconds = static_cast<int>(runTime) % 60;
    
    DrawText("Run Statistics:", centerX - 120, centerY - 20, 24, WHITE);
    DrawText(TextFormat("Time: %02d:%02d", minutes, seconds),
             centerX - 120, centerY + 20, 20, GRAY);
    DrawText(TextFormat("Enemies Killed: %d", enemiesKilled),
             centerX - 120, centerY + 50, 20, GRAY);
    DrawText(TextFormat("Rooms Cleared: %d", roomsCleared),
             centerX - 120, centerY + 80, 20, GRAY);
    
    // Options
    DrawText("Press ENTER to Restart", centerX - 150, centerY + 150, 24, YELLOW);
    DrawText("Press ESC to Main Menu", centerX - 150, centerY + 180, 20, GRAY);
}

void Game::renderVictoryScreen() {
    ClearBackground(BLACK);
    
    int centerX = GetScreenWidth() / 2;
    int centerY = GetScreenHeight() / 2;
    
    // Victory message
    DrawText("VICTORY!", centerX - 120, centerY - 200, 60, GOLD);
    DrawText("You have escaped Hell!", centerX - 180, centerY - 130, 30, WHITE);
    
    // Final statistics
    float runTime = GetTime() - runStartTime;
    int minutes = static_cast<int>(runTime) / 60;
    int seconds = static_cast<int>(runTime) % 60;
    
    DrawText("Final Statistics:", centerX - 120, centerY - 60, 24, WHITE);
    DrawText(TextFormat("Total Time: %02d:%02d", minutes, seconds),
             centerX - 120, centerY - 20, 20, GRAY);
    DrawText(TextFormat("Enemies Killed: %d", enemiesKilled),
             centerX - 120, centerY + 10, 20, GRAY);
    DrawText(TextFormat("Rooms Cleared: %d", roomsCleared),
             centerX - 120, centerY + 40, 20, GRAY);
    if (skillSystem) {
        DrawText(TextFormat("Soul Shards Collected: %d", skillSystem->getSoulShards()),
                 centerX - 120, centerY + 70, 20, GRAY);
    }
    
    // Options
    DrawText("Press ENTER to return to Main Menu", centerX - 200, centerY + 150, 24, YELLOW);
}

void Game::renderSettingsMenu() {
    ClearBackground(BLACK);
    
    int centerX = GetScreenWidth() / 2;
    int menuY = 100;
    
    DrawText("SETTINGS", centerX - 100, 50, 40, WHITE);
    DrawText("Press ESC to go back", centerX - 120, GetScreenHeight() - 50, 20, GRAY);
    
    // Settings will be implemented with actual UI controls
    DrawText("Settings menu - Coming Soon", centerX - 150, menuY + 100, 24, GRAY);
    DrawText("Master Volume: (Not yet implemented)", centerX - 200, menuY + 150, 20, WHITE);
    DrawText("Music Volume: (Not yet implemented)", centerX - 200, menuY + 180, 20, WHITE);
    DrawText("SFX Volume: (Not yet implemented)", centerX - 200, menuY + 210, 20, WHITE);
    DrawText("Mouse Sensitivity: (Not yet implemented)", centerX - 200, menuY + 240, 20, WHITE);
}

void Game::renderCredits() {
    ClearBackground(BLACK);
    
    int centerX = GetScreenWidth() / 2;
    int centerY = GetScreenHeight() / 2;
    
    DrawText("CREDITS", centerX - 80, 100, 40, WHITE);
    
    DrawText("Developers:", centerX - 80, centerY - 100, 24, WHITE);
    DrawText("Alperen CIVICI", centerX - 100, centerY - 60, 20, GRAY);
    DrawText("Burkay CAKAR", centerX - 100, centerY - 30, 20, GRAY);
    
    DrawText("SENG479 Final Project", centerX - 120, centerY + 50, 20, GRAY);
    DrawText("Vis Soldat v0.1.0", centerX - 100, centerY + 80, 18, DARKGRAY);
    
    DrawText("Press ESC to go back", centerX - 120, GetScreenHeight() - 50, 20, GRAY);
}

void Game::pauseGame() {
    if (currentState == GameState::PLAYING) {
        currentState = GameState::PAUSED;
        EnableCursor();
    }
}

void Game::resumeGame() {
    if (currentState == GameState::PAUSED) {
        currentState = GameState::PLAYING;
        DisableCursor();
    }
}

