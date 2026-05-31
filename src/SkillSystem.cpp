#include "SkillSystem.h"
#include "Config.h"
#include "Logger.h"

SkillSystem::SkillSystem() : soulShards(0) {
    initializeSkills();
}

SkillSystem::~SkillSystem() {
}

void SkillSystem::initializeSkills() {
    skills.clear();
    
    skills.push_back(Skill(
        SkillType::HEALTH_UPGRADE,
        "Health Boost",
        "Increases maximum HP by " + std::to_string(Config::Skills::HEALTH_UPGRADE_AMOUNT),
        Config::Skills::HEALTH_UPGRADE_COST,
        50 // Cost increases by 50 per level
    ));
    
    skills.push_back(Skill(
        SkillType::DAMAGE_UPGRADE,
        "Damage Boost",
        "Increases damage by " + std::to_string(static_cast<int>(Config::Skills::DAMAGE_UPGRADE_MULTIPLIER * 100)) + "%",
        Config::Skills::DAMAGE_UPGRADE_COST,
        75
    ));
    
    skills.push_back(Skill(
        SkillType::MOBILITY_UPGRADE,
        "Speed Boost",
        "Increases movement speed by " + std::to_string(static_cast<int>(Config::Skills::MOBILITY_UPGRADE_MULTIPLIER * 100)) + "%",
        Config::Skills::MOBILITY_UPGRADE_COST,
        40
    ));
    
    skills.push_back(Skill(
        SkillType::LIFESTEAL_UPGRADE,
        "Lifesteal",
        "Restore " + std::to_string(static_cast<int>(Config::Skills::LIFESTEAL_PERCENT * 100)) + "% of damage dealt as HP",
        Config::Skills::HEALTH_UPGRADE_COST, // Same cost as health
        50
    ));
}

bool SkillSystem::upgradeSkill(int skillIndex, Player* player) {
    if (skillIndex < 0 || skillIndex >= static_cast<int>(skills.size())) {
        return false;
    }
    
    return upgradeSkill(skills[skillIndex].type, player);
}

bool SkillSystem::upgradeSkill(SkillType type, Player* player) {
    if (!player) return false;
    
    Skill* skill = getSkill(type);
    if (!skill) return false;
    
    if (!skill->canUpgrade()) {
        LOG_WARNING("Skill " + skill->name + " is already at max level");
        return false;
    }
    
    int cost = skill->getUpgradeCost();
    if (soulShards < cost) {
        LOG_WARNING("Not enough soul shards. Need " + std::to_string(cost) + ", have " + std::to_string(soulShards));
        return false;
    }
    
    // Apply upgrade
    switch (type) {
        case SkillType::HEALTH_UPGRADE:
            player->upgradeHealth();
            break;
        case SkillType::DAMAGE_UPGRADE:
            player->upgradeDamage();
            break;
        case SkillType::MOBILITY_UPGRADE:
            player->upgradeMobility();
            break;
        case SkillType::LIFESTEAL_UPGRADE:
            // Lifesteal will be handled in combat system
            break;
    }
    
    soulShards -= cost;
    skill->currentLevel++;
    
    LOG_INFO("Upgraded " + skill->name + " to level " + std::to_string(skill->currentLevel));
    return true;
}

Skill* SkillSystem::getSkill(SkillType type) {
    for (auto& skill : skills) {
        if (skill.type == type) {
            return &skill;
        }
    }
    return nullptr;
}

void SkillSystem::reset() {
    soulShards = 0;
    for (auto& skill : skills) {
        skill.currentLevel = 0;
    }
}

