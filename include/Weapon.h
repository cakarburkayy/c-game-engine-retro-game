#ifndef WEAPON_H
#define WEAPON_H

#include "Config.h"

enum class WeaponType {
    MELEE,
    MID_RANGE,
    LONG_RANGE
};

class Weapon {
private:
    WeaponType type;
    int damage;
    float range;
    int maxAmmo;
    int currentAmmo;
    float reloadTime;
    float reloadTimer;
    bool isReloading;
    float fireRate;
    float fireCooldown;
    
public:
    Weapon(WeaponType type);
    ~Weapon();
    
    WeaponType getType() const { return type; }
    int getDamage() const { return damage; }
    float getRange() const { return range; }
    int getCurrentAmmo() const { return currentAmmo; }
    int getMaxAmmo() const { return maxAmmo; }
    bool canFire() const;
    bool canReload() const;
    bool getIsReloading() const { return isReloading; }
    float getReloadProgress() const;
    
    void fire();
    void startReload();
    void update(float deltaTime);
    void addAmmo(int amount);
};

#endif // WEAPON_H

