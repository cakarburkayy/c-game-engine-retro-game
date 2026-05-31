#ifndef CONFIG_H
#define CONFIG_H

#include <cstddef>

// Game Configuration Constants
namespace Config {
    // Window Settings
    constexpr int DEFAULT_WIDTH = 1920;
    constexpr int DEFAULT_HEIGHT = 1080;
    constexpr int TARGET_FPS = 60;
    constexpr const char* WINDOW_TITLE = "Vis Soldat";
    constexpr float DEFAULT_FOV = 90.0f;
    constexpr float DEFAULT_MOUSE_SENSITIVITY = 1.5f;  // Responsive Doom-style look
    
    // Player Settings
    namespace Player {
        constexpr float BASE_SPEED = 12.0f; // Doom-style: responsive but controllable
        constexpr float JUMP_HEIGHT = 4.0f;  // Moderate jump height
        constexpr float DASH_DISTANCE = 8.0f; // Quick dash distance
        constexpr float COLLISION_WIDTH = 0.8f;
        constexpr float COLLISION_HEIGHT = 1.8f;
        
        // Class base stats
        namespace Berserker {
            constexpr int BASE_HP = 100;
            constexpr int BASE_ARMOR = 0;
            constexpr float SPEED_MULTIPLIER = 1.2f;
            constexpr float DASH_COOLDOWN = 1.5f;
            constexpr int MELEE_DAMAGE = 40;
            constexpr float MELEE_COOLDOWN = 0.4f;
        }
        
        namespace Hunter {
            constexpr int BASE_HP = 100;
            constexpr int BASE_ARMOR = 25;
            constexpr float SPEED_MULTIPLIER = 1.0f;
            constexpr float DASH_COOLDOWN = 2.5f;
            constexpr int MELEE_DAMAGE = 15;
            constexpr float MELEE_COOLDOWN = 0.8f;
        }
        
        namespace Tank {
            constexpr int BASE_HP = 150;
            constexpr int BASE_ARMOR = 100;
            constexpr float SPEED_MULTIPLIER = 0.8f;
            constexpr float DASH_COOLDOWN = 4.0f;
            constexpr int MELEE_DAMAGE = 15;
            constexpr float MELEE_COOLDOWN = 0.8f;
        }
    }
    
    // Combat Settings - Doom-style responsive combat
    namespace Combat {
        constexpr float MELEE_RANGE = 3.0f;  // Close quarters
        constexpr float MID_RANGE_WEAPON_DAMAGE = 70;
        constexpr float MID_RANGE_WEAPON_RANGE = 30.0f;  // Shotgun range
        constexpr float LONG_RANGE_WEAPON_DAMAGE = 15;
        constexpr float LONG_RANGE_WEAPON_RANGE = 100.0f;  // Rifle range
        constexpr int MID_RANGE_AMMO_CAPACITY = 50;
        constexpr int LONG_RANGE_AMMO_CAPACITY = 200;
        constexpr float MID_RANGE_RELOAD_TIME = 1.5f;
        constexpr float LONG_RANGE_RELOAD_TIME = 2.0f;
        constexpr float PROJECTILE_SPEED = 80.0f;  // Fast projectiles
        constexpr float CRITICAL_HIT_CHANCE = 0.1f; // 10%
        constexpr float CRITICAL_HIT_MULTIPLIER = 2.0f;
        constexpr float HEADSHOT_MULTIPLIER = 2.0f;
        constexpr float ARMOR_REDUCTION = 0.3f; // 30% damage reduction
        constexpr float INVINCIBILITY_FRAMES = 0.5f;  // Quick i-frames
    }
    
    // Enemy Settings - Doom-style: enemies are slower than player
    namespace Enemy {
        constexpr float COLLISION_RADIUS = 1.0f;
        constexpr float AGGRO_RANGE = 50.0f;  // Detection range
        constexpr float MELEE_ATTACK_RANGE = 2.5f;  // Close combat
        constexpr float RANGED_ATTACK_RANGE = 25.0f;  // Ranged attacks
        constexpr float ATTACK_COOLDOWN = 2.0f;  // More time to react
        constexpr float SPAWN_DELAY = 0.5f;  // Quick spawn
        
        // Enemy types - Speed is fraction of player speed for fair gameplay
        namespace Zebani {
            constexpr int HP = 60;
            constexpr int DAMAGE = 10;
            constexpr float SPEED_MULTIPLIER = 0.45f;  // Slow melee chaser
        }
        
        namespace SmallDjinn {
            constexpr int HP = 40;
            constexpr int DAMAGE = 8;
            constexpr float SPEED_MULTIPLIER = 0.35f;  // Slow ranged
            constexpr float ATTACK_RANGE = 20.0f;
        }
        
        namespace Ifrit {
            constexpr int HP = 120;
            constexpr int DAMAGE = 20;
            constexpr float SPEED_MULTIPLIER = 0.40f;  // Medium threat
        }
        
        namespace Minotaur {
            constexpr int HP = 350;
            constexpr int DAMAGE = 30;
            constexpr float SPEED_MULTIPLIER = 0.25f;  // Heavy, very slow
        }
        
        namespace Witch {
            constexpr int HP = 80;
            constexpr int DAMAGE = 12;
            constexpr float SPEED_MULTIPLIER = 0.30f;  // Ranged caster
        }
        
        // Elite multipliers
        constexpr float ELITE_HP_MULTIPLIER = 2.0f;
        constexpr float ELITE_DAMAGE_MULTIPLIER = 1.5f;
    }
    
    // Boss Settings - Big arena fights
    namespace Boss {
        constexpr float ARENA_SIZE = 40.0f;  // Large boss arena
        constexpr float PHASE_2_HP_THRESHOLD = 0.5f; // 50% HP
        constexpr float ENRAGE_HP_THRESHOLD = 0.2f; // 20% HP
        constexpr float ENRAGE_SPEED_MULTIPLIER = 1.3f;  // Slight speed boost
        constexpr float BOSS_SPEED_MULTIPLIER = 0.35f;  // Slower than player
        
        namespace Stage1 {
            constexpr int HP = 800;
            constexpr int DAMAGE = 15;
        }
        
        namespace Stage2 {
            constexpr int HP = 1500;
            constexpr int DAMAGE = 22;
        }
        
        namespace Stage3 {
            constexpr int HP = 2500;
            constexpr int DAMAGE = 35;
        }
    }
    
    // Dungeon Settings - Doom-style room sizes
    namespace Dungeon {
        constexpr int MIN_ROOMS_PER_STAGE = 6;
        constexpr int MAX_ROOMS_PER_STAGE = 10;
        constexpr float MIN_ROOM_SIZE = 15.0f;  // Small combat room
        constexpr float MAX_ROOM_SIZE = 35.0f;  // Large arena
        constexpr float CORRIDOR_WIDTH = 4.0f;  // Tight corridors
        
        // Enemy spawn counts per room - manageable groups
        constexpr int STAGE1_MIN_ENEMIES = 2;
        constexpr int STAGE1_MAX_ENEMIES = 4;
        constexpr int STAGE2_MIN_ENEMIES = 3;
        constexpr int STAGE2_MAX_ENEMIES = 6;
        constexpr int STAGE3_MIN_ENEMIES = 5;
        constexpr int STAGE3_MAX_ENEMIES = 8;
    }
    
    // Drop Rates
    namespace Drops {
        constexpr float AMMO_DROP_CHANCE = 0.3f; // 30%
        constexpr float HEALTH_DROP_CHANCE = 0.1f; // 10%
        constexpr float SOUL_SHARD_DROP_CHANCE = 0.4f; // 40%
        constexpr int SOUL_SHARD_MIN = 1;
        constexpr int SOUL_SHARD_MAX_WEAK = 3;
        constexpr int SOUL_SHARD_MAX_STRONG = 10;
        constexpr int AMMO_PICKUP_AMOUNT_PERCENT = 10; // 10% of max capacity
        constexpr int HEALTH_PICKUP_AMOUNT = 25;
    }
    
    // XP System
    namespace XP {
        constexpr int WEAK_ENEMY_XP = 10;
        constexpr int ELITE_ENEMY_XP = 50;
        constexpr int BOSS_XP = 500;
        constexpr int BOSS_XP_MULTIPLIER = 10;
        constexpr int MAX_LEVEL = 30;
        constexpr float XP_MULTIPLIER = 1.5f;
        constexpr int BASE_XP_PER_LEVEL = 100;
    }
    
    // Skill System
    namespace Skills {
        constexpr int MAX_SKILL_LEVEL = 5;
        constexpr int HEALTH_UPGRADE_COST = 150;
        constexpr int HEALTH_UPGRADE_AMOUNT = 20;
        constexpr int DAMAGE_UPGRADE_COST = 200;
        constexpr float DAMAGE_UPGRADE_MULTIPLIER = 0.1f; // +10%
        constexpr int MOBILITY_UPGRADE_COST = 120;
        constexpr float MOBILITY_UPGRADE_MULTIPLIER = 0.05f; // +5%
        constexpr float LIFESTEAL_PERCENT = 0.05f; // 5%
        
        // Ability cooldowns
        constexpr float Q_ABILITY_COOLDOWN = 8.0f;
        constexpr float E_ABILITY_COOLDOWN = 15.0f;
    }
    
    // Physics - Doom-style movement feel
    namespace Physics {
        constexpr float GRAVITY = 25.0f;  // Moderate gravity
        constexpr float FALL_DAMAGE_THRESHOLD = 10.0f;
        constexpr float JUMP_VELOCITY = 8.0f;  // Initial jump speed
    }
    
    // Visual Effects
    namespace Effects {
        constexpr float HIT_EFFECT_DURATION = 0.5f;
        constexpr float BLOOD_PARTICLE_LIFETIME = 5.0f;
        constexpr int BLOOD_PARTICLE_COUNT = 15;
        constexpr float DAMAGE_NUMBER_LIFETIME = 1.0f;
        constexpr float DAMAGE_NUMBER_SPEED = 50.0f;
        constexpr float SCREEN_SHAKE_INTENSITY = 0.5f;
        constexpr float SCREEN_SHAKE_DURATION = 0.2f;
        constexpr int MAX_PARTICLES = 1000;
        constexpr float STUN_DURATION = 1.5f;
    }
    
    // UI Settings
    namespace UI {
        constexpr int FONT_SIZE = 24;
        constexpr int MINIMAP_SIZE = 200;
        constexpr float UI_FADE_TIME = 0.3f;
        constexpr float HEALTH_BAR_SHOW_TIME = 3.0f;
    }
    
    // Audio Settings
    namespace Audio {
        constexpr float MASTER_VOLUME = 1.0f;
        constexpr float MUSIC_VOLUME = 0.7f;
        constexpr float SFX_VOLUME = 1.0f;
        constexpr int MAX_AUDIO_CHANNELS = 32;
        constexpr float MUSIC_FADE_TIME = 2.0f;
    }
    
    // Lighting - Dark dungeon atmosphere
    namespace Lighting {
        constexpr int AMBIENT_R = 60;
        constexpr int AMBIENT_G = 60;
        constexpr int AMBIENT_B = 70;
        constexpr int MAX_POINT_LIGHTS_PER_ROOM = 3;
        constexpr float FOG_START = 30.0f;
        constexpr float FOG_END = 80.0f;
    }
    
    // Equipment Bonuses
    namespace Equipment {
        constexpr int RING_DAMAGE_BONUS = 5;
        constexpr int NECKLACE_HP_BONUS = 10;
        constexpr float BOOTS_SPEED_BONUS = 0.05f; // +5%
    }
    
    // File Paths
    namespace Paths {
        constexpr const char* USER_DATA_DIR = "./user_data/";
        constexpr const char* LOG_DIR = "./logs/";
        constexpr const char* LOG_FILE = "./logs/game_debug.log";
        constexpr const char* SETTINGS_FILE = "./user_data/settings.ini";
    }
    
    // Memory
    constexpr size_t MAX_MEMORY_MB = 512;
}

#endif // CONFIG_H

