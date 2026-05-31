#include "Enemy.h"
#include "Config.h"
#include "raymath.h"
#include <cmath>

Enemy::Enemy(EnemyType type, const Vector3& pos, bool elite) 
    : type(type), position(pos), isElite(elite) {
    
    velocity = {0, 0, 0};
    attackCooldownTimer = 0.0f;
    spawnDelay = Config::Enemy::SPAWN_DELAY;
    isStunned = false;
    stunTimer = 0.0f;
    isAlive = true;
    
    // Initialize stats based on type
    switch (type) {
        case EnemyType::ZEBANI:
            maxHP = Config::Enemy::Zebani::HP;
            damage = Config::Enemy::Zebani::DAMAGE;
            speedMultiplier = Config::Enemy::Zebani::SPEED_MULTIPLIER;
            attackRange = Config::Enemy::MELEE_ATTACK_RANGE;
            break;
        case EnemyType::SMALL_DJINN:
            maxHP = Config::Enemy::SmallDjinn::HP;
            damage = Config::Enemy::SmallDjinn::DAMAGE;
            speedMultiplier = Config::Enemy::SmallDjinn::SPEED_MULTIPLIER;
            attackRange = Config::Enemy::SmallDjinn::ATTACK_RANGE;
            break;
        case EnemyType::IFRIT:
            maxHP = Config::Enemy::Ifrit::HP;
            damage = Config::Enemy::Ifrit::DAMAGE;
            speedMultiplier = Config::Enemy::Ifrit::SPEED_MULTIPLIER;
            attackRange = Config::Enemy::RANGED_ATTACK_RANGE;
            break;
        case EnemyType::MINOTAUR:
            maxHP = Config::Enemy::Minotaur::HP;
            damage = Config::Enemy::Minotaur::DAMAGE;
            speedMultiplier = Config::Enemy::Minotaur::SPEED_MULTIPLIER;
            attackRange = Config::Enemy::MELEE_ATTACK_RANGE;
            break;
        case EnemyType::WITCH:
            maxHP = Config::Enemy::Witch::HP;
            damage = Config::Enemy::Witch::DAMAGE;
            speedMultiplier = Config::Enemy::Witch::SPEED_MULTIPLIER;
            attackRange = Config::Enemy::RANGED_ATTACK_RANGE;
            break;
    }
    
    // Apply elite multipliers
    if (isElite) {
        maxHP = static_cast<int>(maxHP * Config::Enemy::ELITE_HP_MULTIPLIER);
        damage = static_cast<int>(damage * Config::Enemy::ELITE_DAMAGE_MULTIPLIER);
    }
    
    currentHP = maxHP;
    attackCooldown = Config::Enemy::ATTACK_COOLDOWN;
}

Enemy::~Enemy() {
}

bool Enemy::canAttack() const {
    if (!isSpawned()) return false;
    if (isStunned) return false;
    return attackCooldownTimer <= 0.0f;
}

void Enemy::takeDamage(int amount) {
    currentHP -= amount;
    if (currentHP <= 0) {
        currentHP = 0;
        isAlive = false;
    }
}

void Enemy::attack() {
    if (canAttack()) {
        attackCooldownTimer = attackCooldown;
    }
}

void Enemy::stun(float duration) {
    isStunned = true;
    stunTimer = duration;
}

void Enemy::update(float deltaTime) {
    if (spawnDelay > 0.0f) {
        spawnDelay -= deltaTime;
        return;
    }
    
    if (attackCooldownTimer > 0.0f) {
        attackCooldownTimer -= deltaTime;
    }
    
    if (isStunned) {
        stunTimer -= deltaTime;
        if (stunTimer <= 0.0f) {
            isStunned = false;
        }
    }
    
    // Update position based on velocity
    position = Vector3Add(position, Vector3Scale(velocity, deltaTime));
}

void Enemy::moveTowards(const Vector3& target, float deltaTime) {
    if (!isSpawned() || isStunned) {
        velocity = {0, 0, 0};
        return;
    }
    
    Vector3 direction = Vector3Subtract(target, position);
    float distance = Vector3Length(direction);
    
    if (distance > 0.1f) {
        direction = Vector3Normalize(direction);
        float speed = Config::Player::BASE_SPEED * speedMultiplier;
        velocity = Vector3Scale(direction, speed);
    } else {
        velocity = {0, 0, 0};
    }
}

float Enemy::distanceTo(const Vector3& target) const {
    return Vector3Distance(position, target);
}

bool Enemy::isInRange(const Vector3& target) const {
    return distanceTo(target) <= attackRange;
}

