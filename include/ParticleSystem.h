#ifndef PARTICLESYSTEM_H
#define PARTICLESYSTEM_H

#include "raylib.h"
#include "Config.h"
#include <vector>
#include <random>
#include <algorithm>

struct Particle {
    Vector3 position;
    Vector3 velocity;
    Color color;
    float lifetime;
    float maxLifetime;
    float size;
    
    Particle() : lifetime(0), maxLifetime(0), size(1.0f) {}
    Particle(const Vector3& pos, const Vector3& vel, Color col, float life, float s)
        : position(pos), velocity(vel), color(col), lifetime(life), maxLifetime(life), size(s) {}
    
    bool isAlive() const { return lifetime > 0.0f; }
    void update(float deltaTime) {
        lifetime -= deltaTime;
        position.x += velocity.x * deltaTime;
        position.y += velocity.y * deltaTime;
        position.z += velocity.z * deltaTime;
        velocity.y -= Config::Physics::GRAVITY * 0.1f * deltaTime; // Gravity effect
    }
};

class ParticleSystem {
private:
    std::vector<Particle> particles;
    std::mt19937 rng;
    
public:
    ParticleSystem();
    ~ParticleSystem();
    
    void update(float deltaTime);
    void render();
    
    void spawnBloodParticles(const Vector3& position, int count);
    void spawnDamageNumber(const Vector3& position, int damage);
    void spawnLevelUpEffect(const Vector3& position);
    void spawnHitEffect(const Vector3& position);
    
    void clear();
    int getParticleCount() const { return static_cast<int>(particles.size()); }
};

#endif // PARTICLESYSTEM_H

