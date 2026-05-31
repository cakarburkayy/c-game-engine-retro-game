#include "Weapon.h"
#include "Config.h"

Weapon::Weapon(WeaponType type) : type(type) {
    isReloading = false;
    reloadTimer = 0.0f;
    fireCooldown = 0.0f;
    fireRate = 0.1f; // Default fire rate
    
    switch (type) {
        case WeaponType::MELEE:
            damage = Config::Player::Berserker::MELEE_DAMAGE; // Will be overridden by player class
            range = Config::Combat::MELEE_RANGE;
            maxAmmo = -1; // Infinite
            currentAmmo = -1;
            reloadTime = 0.0f;
            break;
        case WeaponType::MID_RANGE:
            damage = Config::Combat::MID_RANGE_WEAPON_DAMAGE;
            range = Config::Combat::MID_RANGE_WEAPON_RANGE;
            maxAmmo = Config::Combat::MID_RANGE_AMMO_CAPACITY;
            currentAmmo = maxAmmo;
            reloadTime = Config::Combat::MID_RANGE_RELOAD_TIME;
            fireRate = 0.15f;
            break;
        case WeaponType::LONG_RANGE:
            damage = Config::Combat::LONG_RANGE_WEAPON_DAMAGE;
            range = Config::Combat::LONG_RANGE_WEAPON_RANGE;
            maxAmmo = Config::Combat::LONG_RANGE_AMMO_CAPACITY;
            currentAmmo = maxAmmo;
            reloadTime = Config::Combat::LONG_RANGE_RELOAD_TIME;
            fireRate = 0.05f;
            break;
    }
}

Weapon::~Weapon() {
}

bool Weapon::canFire() const {
    if (isReloading) return false;
    if (fireCooldown > 0.0f) return false;
    
    if (type == WeaponType::MELEE) {
        return true;
    }
    
    return currentAmmo > 0;
}

bool Weapon::canReload() const {
    if (type == WeaponType::MELEE) return false;
    if (isReloading) return false;
    return currentAmmo < maxAmmo;
}

float Weapon::getReloadProgress() const {
    if (!isReloading) return 1.0f;
    return 1.0f - (reloadTimer / reloadTime);
}

void Weapon::fire() {
    if (!canFire()) return;
    
    if (type != WeaponType::MELEE) {
        currentAmmo--;
        fireCooldown = fireRate;
    }
}

void Weapon::startReload() {
    if (!canReload()) return;
    
    isReloading = true;
    reloadTimer = reloadTime;
}

void Weapon::update(float deltaTime) {
    if (fireCooldown > 0.0f) {
        fireCooldown -= deltaTime;
    }
    
    if (isReloading) {
        reloadTimer -= deltaTime;
        if (reloadTimer <= 0.0f) {
            isReloading = false;
            currentAmmo = maxAmmo;
        }
    }
}

void Weapon::addAmmo(int amount) {
    if (type == WeaponType::MELEE) return;
    
    int ammoToAdd = (maxAmmo * Config::Drops::AMMO_PICKUP_AMOUNT_PERCENT) / 100;
    if (ammoToAdd < 1) ammoToAdd = 1;
    
    currentAmmo += ammoToAdd;
    if (currentAmmo > maxAmmo) {
        currentAmmo = maxAmmo;
    }
}

