#ifndef PLAYER_H
#define PLAYER_H

#include "raylib.h"
#include "PlayerClass.h"
#include "Config.h"
#include <vector>

class Player {
private:
    PlayerClass playerClass;
    
    // Position and movement
    Vector3 position;
    Vector3 velocity;
    float yaw; // Horizontal rotation
    float pitch; // Vertical rotation
    
    // Stats
    int maxHP;
    int currentHP;
    int maxArmor;
    int currentArmor;
    float speedMultiplier;
    
    // Combat
    int meleeDamage;
    float meleeCooldown;
    float meleeCooldownTimer;
    
    // Abilities
    float dashCooldown;
    float dashCooldownTimer;
    float qAbilityCooldown;
    float qAbilityCooldownTimer;
    float eAbilityCooldown;
    float eAbilityCooldownTimer;
    
    // Status effects
    float invincibilityTimer;
    bool isDashing;
    float dashTimer;
    Vector3 dashDirection;
    
    // Ability buffs
    bool qAbilityActive;
    float qAbilityDuration;
    bool eAbilityActive;
    float eAbilityDuration;
    
    // Soul shards (currency)
    int soulShards;
    
    // Equipment bonuses
    int damageBonus;
    int hpBonus;
    float speedBonus;
    
    // Level and XP
    int level;
    int currentXP;
    int xpToNextLevel;
    
    void calculateXPToNextLevel();
    
public:
    Player(PlayerClass cls);
    ~Player();
    
    // Getters
    Vector3 getPosition() const { return position; }
    Vector3 getVelocity() const { return velocity; }
    float getYaw() const { return yaw; }
    float getPitch() const { return pitch; }
    int getCurrentHP() const { return currentHP; }
    int getMaxHP() const { return maxHP; }
    int getCurrentArmor() const { return currentArmor; }
    int getMaxArmor() const { return maxArmor; }
    PlayerClass getClass() const { return playerClass; }
    float getSpeedMultiplier() const { return speedMultiplier + speedBonus; }
    int getMeleeDamage() const { return meleeDamage + damageBonus; }
    bool isInvincible() const { return invincibilityTimer > 0.0f; }
    bool canDash() const { return dashCooldownTimer <= 0.0f; }
    bool canUseQAbility() const { return qAbilityCooldownTimer <= 0.0f; }
    bool canUseEAbility() const { return eAbilityCooldownTimer <= 0.0f; }
    bool isQAbilityActive() const { return qAbilityActive; }
    bool isEAbilityActive() const { return eAbilityActive; }
    float getQAbilityCooldown() const { return qAbilityCooldownTimer; }
    float getEAbilityCooldown() const { return eAbilityCooldownTimer; }
    int getSoulShards() const { return soulShards; }
    int getLevel() const { return level; }
    int getCurrentXP() const { return currentXP; }
    int getXPToNextLevel() const { return xpToNextLevel; }
    
    // Setters
    void setPosition(const Vector3& pos) { position = pos; }
    void setYaw(float y) { yaw = y; }
    void setPitch(float p) { pitch = p; }
    
    // Movement
    void move(const Vector3& direction, float deltaTime);
    void jump();
    void dash(const Vector3& direction);
    void update(float deltaTime);
    
    // Combat
    bool canMeleeAttack() const;
    void performMeleeAttack();
    void takeDamage(int damage);
    void heal(int amount);
    void addArmor(int amount);
    
    // Abilities
    void useQAbility();
    void useEAbility();
    
    // Status
    void applyInvincibility(float duration);
    bool isAlive() const { return currentHP > 0; }
    
    // XP and Leveling
    void addXP(int amount);
    void levelUp();
    
    // Soul Shards
    void addSoulShards(int amount) { soulShards += amount; }
    bool spendSoulShards(int amount);
    
    // Equipment
    void addDamageBonus(int bonus) { damageBonus += bonus; }
    void addHPBonus(int bonus) { hpBonus += bonus; maxHP += bonus; currentHP += bonus; }
    void addSpeedBonus(float bonus) { speedBonus += bonus; }
    
    // Skills
    void upgradeHealth();
    void upgradeDamage();
    void upgradeMobility();
};

#endif // PLAYER_H

