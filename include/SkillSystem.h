#ifndef SKILLSYSTEM_H
#define SKILLSYSTEM_H

#include "Player.h"
#include "Config.h"
#include <vector>
#include <string>

enum class SkillType {
    HEALTH_UPGRADE,
    DAMAGE_UPGRADE,
    MOBILITY_UPGRADE,
    LIFESTEAL_UPGRADE
};

struct Skill {
    SkillType type;
    std::string name;
    std::string description;
    int currentLevel;
    int maxLevel;
    int cost;
    int costIncrease; // Cost increases per level
    
    Skill(SkillType t, const std::string& n, const std::string& desc, int c, int costInc)
        : type(t), name(n), description(desc), currentLevel(0), maxLevel(Config::Skills::MAX_SKILL_LEVEL),
          cost(c), costIncrease(costInc) {}
    
    bool canUpgrade() const { return currentLevel < maxLevel; }
    int getUpgradeCost() const { return cost + (currentLevel * costIncrease); }
};

class SkillSystem {
private:
    std::vector<Skill> skills;
    int soulShards;
    
    void initializeSkills();
    
public:
    SkillSystem();
    ~SkillSystem();
    
    void addSoulShards(int amount) { soulShards += amount; }
    int getSoulShards() const { return soulShards; }
    
    bool upgradeSkill(int skillIndex, Player* player);
    bool upgradeSkill(SkillType type, Player* player);
    
    const std::vector<Skill>& getSkills() const { return skills; }
    Skill* getSkill(SkillType type);
    
    void reset(); // Reset for new run
};

#endif // SKILLSYSTEM_H

