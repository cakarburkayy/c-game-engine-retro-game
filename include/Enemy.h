#ifndef ENEMY_H
#define ENEMY_H

#include "raylib.h"
#include "Config.h"

enum class EnemyType {
    ZEBANI,
    SMALL_DJINN,
    IFRIT,
    MINOTAUR,
    WITCH
};

class Enemy {
protected:
    EnemyType type;
    Vector3 position;
    Vector3 velocity;
    int maxHP;
    int currentHP;
    int damage;
    float speedMultiplier;
    float attackRange;
    float attackCooldown;
    float attackCooldownTimer;
    float spawnDelay;
    bool isElite;
    bool isStunned;
    float stunTimer;
    bool isAlive;
    
public:
    Enemy(EnemyType type, const Vector3& pos, bool elite = false);
    ~Enemy();
    
    EnemyType getType() const { return type; }
    Vector3 getPosition() const { return position; }
    int getCurrentHP() const { return currentHP; }
    int getMaxHP() const { return maxHP; }
    int getDamage() const { return damage; }
    float getSpeedMultiplier() const { return speedMultiplier; }
    float getAttackRange() const { return attackRange; }
    bool canAttack() const;
    bool isSpawned() const { return spawnDelay <= 0.0f; }
    bool getIsElite() const { return isElite; }
    bool getIsStunned() const { return isStunned; }
    bool getIsAlive() const { return isAlive; }
    
    void setPosition(const Vector3& pos) { position = pos; }
    void setVelocity(const Vector3& vel) { velocity = vel; }
    
    virtual void takeDamage(int amount);
    void attack();
    void stun(float duration);
    virtual void update(float deltaTime);
    void moveTowards(const Vector3& target, float deltaTime);
    
    float distanceTo(const Vector3& target) const;
    bool isInRange(const Vector3& target) const;
};

#endif // ENEMY_H

