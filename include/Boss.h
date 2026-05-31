#ifndef BOSS_H
#define BOSS_H

#include "Enemy.h"
#include "raylib.h"
#include "Config.h"

enum class BossType {
    STAGE1_BOSS,
    STAGE2_BOSS,
    STAGE3_BOSS
};

class Boss : public Enemy {
private:
    BossType bossType;
    int phase; // 1 = Normal, 2 = Phase 2 (50% HP), 3 = Enrage (20% HP)
    float attackPatternTimer;
    float specialAttackCooldown;
    bool isInIntro;
    float introTimer;
    
    void updatePhase();
    void performSpecialAttack();
    
public:
    Boss(BossType type, const Vector3& position);
    ~Boss();
    
    BossType getBossType() const { return bossType; }
    int getPhase() const { return phase; }
    bool getIsInIntro() const { return isInIntro; }
    
    void startIntro();
    void update(float deltaTime) override;
    void takeDamage(int amount) override;
    
    // Boss-specific attacks
    void performPhase1Attack();
    void performPhase2Attack();
    void performEnrageAttack();
};

#endif // BOSS_H

