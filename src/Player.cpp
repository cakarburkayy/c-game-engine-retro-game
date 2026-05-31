#include "Player.h"
#include "Config.h"
#include "Logger.h"
#include "raymath.h"
#include <cmath>

Player::Player(PlayerClass cls) : playerClass(cls) {
    // Initialize based on class
    switch (cls) {
        case PlayerClass::BERSERKER:
            maxHP = Config::Player::Berserker::BASE_HP;
            maxArmor = Config::Player::Berserker::BASE_ARMOR;
            speedMultiplier = Config::Player::Berserker::SPEED_MULTIPLIER;
            dashCooldown = Config::Player::Berserker::DASH_COOLDOWN;
            meleeDamage = Config::Player::Berserker::MELEE_DAMAGE;
            meleeCooldown = Config::Player::Berserker::MELEE_COOLDOWN;
            break;
        case PlayerClass::HUNTER:
            maxHP = Config::Player::Hunter::BASE_HP;
            maxArmor = Config::Player::Hunter::BASE_ARMOR;
            speedMultiplier = Config::Player::Hunter::SPEED_MULTIPLIER;
            dashCooldown = Config::Player::Hunter::DASH_COOLDOWN;
            meleeDamage = Config::Player::Hunter::MELEE_DAMAGE;
            meleeCooldown = Config::Player::Hunter::MELEE_COOLDOWN;
            break;
        case PlayerClass::TANK:
            maxHP = Config::Player::Tank::BASE_HP;
            maxArmor = Config::Player::Tank::BASE_ARMOR;
            speedMultiplier = Config::Player::Tank::SPEED_MULTIPLIER;
            dashCooldown = Config::Player::Tank::DASH_COOLDOWN;
            meleeDamage = Config::Player::Tank::MELEE_DAMAGE;
            meleeCooldown = Config::Player::Tank::MELEE_COOLDOWN;
            break;
    }
    
    currentHP = maxHP;
    currentArmor = maxArmor;
    position = {0, 0, 0};
    velocity = {0, 0, 0};
    yaw = 0.0f;
    pitch = 0.0f;
    
    meleeCooldownTimer = 0.0f;
    dashCooldownTimer = 0.0f;
    qAbilityCooldownTimer = 0.0f;
    eAbilityCooldownTimer = 0.0f;
    invincibilityTimer = 0.0f;
    
    isDashing = false;
    dashTimer = 0.0f;
    
    // Ability buffs
    qAbilityActive = false;
    qAbilityDuration = 0.0f;
    eAbilityActive = false;
    eAbilityDuration = 0.0f;
    
    // Soul shards
    soulShards = 0;
    
    damageBonus = 0;
    hpBonus = 0;
    speedBonus = 0.0f;
    
    level = 1;
    currentXP = 0;
    calculateXPToNextLevel();
}

Player::~Player() {
}

void Player::calculateXPToNextLevel() {
    xpToNextLevel = static_cast<int>((level * Config::XP::BASE_XP_PER_LEVEL) * Config::XP::XP_MULTIPLIER);
}

void Player::move(const Vector3& direction, float deltaTime) {
    if (isDashing) {
        // During dash, move in dash direction with burst speed
        float dashDuration = 0.15f;  // Quick dash
        float dashSpeed = Config::Player::DASH_DISTANCE / dashDuration;
        Vector3 dashMove = Vector3Scale(dashDirection, dashSpeed * deltaTime);
        position = Vector3Add(position, dashMove);
        
        dashTimer -= deltaTime;
        if (dashTimer <= 0.0f) {
            isDashing = false;
        }
    } else {
        // Normal movement - Doom-style responsive movement
        float dirLen = Vector3Length(direction);
        if (dirLen > 0.01f) {
            Vector3 moveDir = Vector3Scale(direction, 1.0f / dirLen);  // Normalize
            float speed = Config::Player::BASE_SPEED * getSpeedMultiplier();
            Vector3 movement = Vector3Scale(moveDir, speed * deltaTime);
            position = Vector3Add(position, movement);
        }
    }
}

void Player::jump() {
    // Simple jump - apply upward velocity if on ground
    // Assume player is on ground if y position is near 0
    if (position.y <= 0.1f) {
        velocity.y = Config::Physics::JUMP_VELOCITY;
    }
}

void Player::dash(const Vector3& direction) {
    if (canDash() && !isDashing) {
        float dirLen = Vector3Length(direction);
        if (dirLen > 0.01f) {
            dashDirection = Vector3Scale(direction, 1.0f / dirLen);  // Normalize
            isDashing = true;
            dashTimer = 0.15f; // Quick dash duration
            dashCooldownTimer = dashCooldown;
        }
    }
}

void Player::update(float deltaTime) {
    // Update cooldowns
    if (meleeCooldownTimer > 0.0f) {
        meleeCooldownTimer -= deltaTime;
    }
    
    if (dashCooldownTimer > 0.0f) {
        dashCooldownTimer -= deltaTime;
    }
    
    if (qAbilityCooldownTimer > 0.0f) {
        qAbilityCooldownTimer -= deltaTime;
    }
    
    if (eAbilityCooldownTimer > 0.0f) {
        eAbilityCooldownTimer -= deltaTime;
    }
    
    if (invincibilityTimer > 0.0f) {
        invincibilityTimer -= deltaTime;
    }
    
    // Update Q ability buff
    if (qAbilityActive) {
        qAbilityDuration -= deltaTime;
        if (qAbilityDuration <= 0.0f) {
            qAbilityActive = false;
            // Remove Q ability buff effects
            switch (playerClass) {
                case PlayerClass::BERSERKER:
                    damageBonus -= 20;
                    break;
                case PlayerClass::HUNTER:
                    speedBonus -= 0.3f;
                    break;
                case PlayerClass::TANK:
                    currentArmor = std::max(0, currentArmor - 50);
                    break;
            }
            LOG_INFO("Q Ability expired");
        }
    }
    
    // Update E ability buff
    if (eAbilityActive) {
        eAbilityDuration -= deltaTime;
        if (eAbilityDuration <= 0.0f) {
            eAbilityActive = false;
            // Remove E ability buff effects
            switch (playerClass) {
                case PlayerClass::TANK:
                    damageBonus -= 15;
                    break;
                default:
                    break;
            }
            LOG_INFO("E Ability expired");
        }
    }
    
    // Apply gravity
    velocity.y -= Config::Physics::GRAVITY * deltaTime;
    
    // Update vertical position
    position.y += velocity.y * deltaTime;
    
    // Simple floor collision - keep player on ground
    if (position.y < 0.0f) {
        position.y = 0.0f;
        velocity.y = 0.0f;
    }
}

bool Player::canMeleeAttack() const {
    return meleeCooldownTimer <= 0.0f;
}

void Player::performMeleeAttack() {
    if (canMeleeAttack()) {
        meleeCooldownTimer = meleeCooldown;
    }
}

void Player::takeDamage(int damage) {
    if (isInvincible()) {
        return;
    }
    
    // Apply armor reduction
    int actualDamage = static_cast<int>(damage * (1.0f - Config::Combat::ARMOR_REDUCTION * (currentArmor / 100.0f)));
    if (actualDamage < 1) actualDamage = 1;
    
    // Reduce armor first
    if (currentArmor > 0) {
        int armorDamage = std::min(currentArmor, actualDamage / 2);
        currentArmor -= armorDamage;
        actualDamage -= armorDamage;
    }
    
    // Apply remaining damage to HP
    currentHP -= actualDamage;
    if (currentHP < 0) {
        currentHP = 0;
    }
    
    // Apply invincibility frames
    applyInvincibility(Config::Combat::INVINCIBILITY_FRAMES);
}

void Player::heal(int amount) {
    currentHP += amount;
    if (currentHP > maxHP) {
        currentHP = maxHP;
    }
}

void Player::addArmor(int amount) {
    currentArmor += amount;
    if (currentArmor > maxArmor) {
        currentArmor = maxArmor;
    }
}

void Player::useQAbility() {
    if (canUseQAbility()) {
        qAbilityCooldownTimer = Config::Skills::Q_ABILITY_COOLDOWN;
        qAbilityActive = true;
        qAbilityDuration = 5.0f;  // 5 seconds buff
        
        // Apply Q ability effects based on class
        switch (playerClass) {
            case PlayerClass::BERSERKER:
                // Blood Rage - increased damage and lifesteal
                damageBonus += 20;
                LOG_INFO("Blood Rage activated! +20 damage for 5 seconds");
                break;
            case PlayerClass::HUNTER:
                // Deadly Focus - increased attack speed and critical chance
                speedBonus += 0.3f;
                LOG_INFO("Deadly Focus activated! +30% speed for 5 seconds");
                break;
            case PlayerClass::TANK:
                // Iron Will - damage reduction and armor boost
                currentArmor += 50;
                LOG_INFO("Iron Will activated! +50 armor for 5 seconds");
                break;
        }
    }
}

void Player::useEAbility() {
    if (canUseEAbility()) {
        eAbilityCooldownTimer = Config::Skills::E_ABILITY_COOLDOWN;
        eAbilityActive = true;
        eAbilityDuration = 3.0f;  // 3 seconds duration
        
        // Apply E ability effects based on class
        switch (playerClass) {
            case PlayerClass::BERSERKER:
                // Ground Slam - stun nearby enemies (handled in Game)
                LOG_INFO("Ground Slam! Stunning nearby enemies!");
                break;
            case PlayerClass::HUNTER:
                // Frost Trap - slow enemies (handled in Game)
                LOG_INFO("Frost Trap placed!");
                break;
            case PlayerClass::TANK:
                // War Cry - taunt and damage boost
                damageBonus += 15;
                LOG_INFO("War Cry! +15 damage for 3 seconds");
                break;
        }
    }
}

bool Player::spendSoulShards(int amount) {
    if (soulShards >= amount) {
        soulShards -= amount;
        return true;
    }
    return false;
}

void Player::applyInvincibility(float duration) {
    invincibilityTimer = duration;
}

void Player::addXP(int amount) {
    currentXP += amount;
    
    while (currentXP >= xpToNextLevel && level < Config::XP::MAX_LEVEL) {
        currentXP -= xpToNextLevel;
        levelUp();
    }
}

void Player::levelUp() {
    level++;
    calculateXPToNextLevel();
    // Level up effects will be handled by game system
    LOG_INFO("Player leveled up to level " + std::to_string(level));
}

void Player::upgradeHealth() {
    maxHP += Config::Skills::HEALTH_UPGRADE_AMOUNT;
    currentHP += Config::Skills::HEALTH_UPGRADE_AMOUNT;
}

void Player::upgradeDamage() {
    // Damage upgrade is handled as a multiplier in combat system
}

void Player::upgradeMobility() {
    speedBonus += Config::Skills::MOBILITY_UPGRADE_MULTIPLIER;
}

