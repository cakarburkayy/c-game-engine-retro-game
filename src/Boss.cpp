#include "Boss.h"
#include "Config.h"
#include "Logger.h"

Boss::Boss(BossType type, const Vector3& position) 
    : Enemy(EnemyType::MINOTAUR, position, false), bossType(type), phase(1),
      attackPatternTimer(0.0f), specialAttackCooldown(0.0f),
      isInIntro(true), introTimer(3.0f) {
    
    // Override enemy stats with boss stats
    switch (type) {
        case BossType::STAGE1_BOSS:
            maxHP = Config::Boss::Stage1::HP;
            damage = Config::Boss::Stage1::DAMAGE;
            break;
        case BossType::STAGE2_BOSS:
            maxHP = Config::Boss::Stage2::HP;
            damage = Config::Boss::Stage2::DAMAGE;
            break;
        case BossType::STAGE3_BOSS:
            maxHP = Config::Boss::Stage3::HP;
            damage = Config::Boss::Stage3::DAMAGE;
            break;
    }
    
    currentHP = maxHP;
    speedMultiplier = Config::Boss::BOSS_SPEED_MULTIPLIER; // Bosses are slower but more powerful
    attackRange = Config::Enemy::MELEE_ATTACK_RANGE * 1.5f; // Larger attack range
    
    startIntro();
}

Boss::~Boss() {
}

void Boss::startIntro() {
    isInIntro = true;
    introTimer = 3.0f; // 3 second intro
    LOG_INFO("Boss intro started");
}

void Boss::update(float deltaTime) {
    if (isInIntro) {
        introTimer -= deltaTime;
        if (introTimer <= 0.0f) {
            isInIntro = false;
            LOG_INFO("Boss intro finished, combat begins");
        }
        return;
    }
    
    // Update phase based on HP
    updatePhase();
    
    // Update timers
    attackPatternTimer += deltaTime;
    if (specialAttackCooldown > 0.0f) {
        specialAttackCooldown -= deltaTime;
    }
    
    // Call base enemy update
    Enemy::update(deltaTime);
    
    // Perform special attacks based on phase
    if (attackPatternTimer >= 2.0f) { // Attack every 2 seconds
        attackPatternTimer = 0.0f;
        
        switch (phase) {
            case 1:
                performPhase1Attack();
                break;
            case 2:
                performPhase2Attack();
                break;
            case 3:
                performEnrageAttack();
                break;
        }
    }
}

void Boss::updatePhase() {
    float hpPercent = static_cast<float>(currentHP) / maxHP;
    
    if (hpPercent <= Config::Boss::ENRAGE_HP_THRESHOLD && phase < 3) {
        phase = 3;
        speedMultiplier *= Config::Boss::ENRAGE_SPEED_MULTIPLIER;
        LOG_INFO("Boss entered ENRAGE phase!");
    } else if (hpPercent <= Config::Boss::PHASE_2_HP_THRESHOLD && phase < 2) {
        phase = 2;
        LOG_INFO("Boss entered Phase 2!");
    }
}

void Boss::takeDamage(int amount) {
    Enemy::takeDamage(amount);
    updatePhase(); // Check phase after taking damage
}

void Boss::performPhase1Attack() {
    // Standard melee attack pattern
    if (canAttack()) {
        attack();
    }
}

void Boss::performPhase2Attack() {
    // More aggressive attack pattern
    if (canAttack()) {
        attack();
    }
    
    // Special attack every 5 seconds
    if (specialAttackCooldown <= 0.0f) {
        performSpecialAttack();
        specialAttackCooldown = 5.0f;
    }
}

void Boss::performEnrageAttack() {
    // Very aggressive, rapid attacks
    if (canAttack()) {
        attack();
    }
    
    // More frequent special attacks
    if (specialAttackCooldown <= 0.0f) {
        performSpecialAttack();
        specialAttackCooldown = 3.0f; // Faster cooldown in enrage
    }
}

void Boss::performSpecialAttack() {
    // Boss-specific special attack
    // This will be handled by the game system for area effects
    LOG_INFO("Boss performed special attack!");
}

