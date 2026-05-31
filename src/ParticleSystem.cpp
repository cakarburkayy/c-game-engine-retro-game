#include "ParticleSystem.h"
#include "Config.h"
#include "raylib.h"
#include <cmath>

ParticleSystem::ParticleSystem() : rng(std::random_device{}()) {
}

ParticleSystem::~ParticleSystem() {
}

void ParticleSystem::update(float deltaTime) {
    for (auto& particle : particles) {
        if (particle.isAlive()) {
            particle.update(deltaTime);
        }
    }
    
    // Remove dead particles
    particles.erase(
        std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return !p.isAlive(); }),
        particles.end()
    );
}

void ParticleSystem::render() {
    // Particles will be rendered in 3D space
    // This is called from Game::renderGameplay()
    for (const auto& particle : particles) {
        if (!particle.isAlive()) continue;
        
        float alpha = particle.lifetime / particle.maxLifetime;
        Color renderColor = particle.color;
        renderColor.a = static_cast<unsigned char>(alpha * 255);
        
        DrawSphere({ particle.position.x, particle.position.y, particle.position.z },
                   particle.size, renderColor);
    }
}

void ParticleSystem::spawnBloodParticles(const Vector3& position, int count) {
    if (particles.size() + count > Config::Effects::MAX_PARTICLES) {
        return; // Don't exceed max particles
    }
    
    std::uniform_real_distribution<float> velXDist(-5.0f, 5.0f);
    std::uniform_real_distribution<float> velYDist(2.0f, 8.0f);
    std::uniform_real_distribution<float> velZDist(-5.0f, 5.0f);
    std::uniform_real_distribution<float> sizeDist(0.1f, 0.3f);
    
    for (int i = 0; i < count; i++) {
        Vector3 velocity = {velXDist(rng), velYDist(rng), velZDist(rng)};
        float size = sizeDist(rng);
        Color color = RED;
        
        particles.push_back(Particle(
            position,
            velocity,
            color,
            Config::Effects::BLOOD_PARTICLE_LIFETIME,
            size
        ));
    }
}

void ParticleSystem::spawnDamageNumber(const Vector3& position, int damage) {
    // Damage numbers are rendered as 2D text, not particles
    // This function is kept for consistency but actual rendering is in UI
}

void ParticleSystem::spawnLevelUpEffect(const Vector3& position) {
    // Spawn golden particles for level up
    std::uniform_real_distribution<float> velXDist(-3.0f, 3.0f);
    std::uniform_real_distribution<float> velYDist(5.0f, 10.0f);
    std::uniform_real_distribution<float> velZDist(-3.0f, 3.0f);
    std::uniform_real_distribution<float> sizeDist(0.2f, 0.5f);
    
    for (int i = 0; i < 30; i++) {
        Vector3 velocity = {velXDist(rng), velYDist(rng), velZDist(rng)};
        float size = sizeDist(rng);
        Color color = GOLD;
        
        particles.push_back(Particle(
            position,
            velocity,
            color,
            2.0f,
            size
        ));
    }
}

void ParticleSystem::spawnHitEffect(const Vector3& position) {
    // Small spark effect on hit
    std::uniform_real_distribution<float> velXDist(-2.0f, 2.0f);
    std::uniform_real_distribution<float> velYDist(-2.0f, 2.0f);
    std::uniform_real_distribution<float> velZDist(-2.0f, 2.0f);
    
    for (int i = 0; i < 5; i++) {
        Vector3 velocity = {velXDist(rng), velYDist(rng), velZDist(rng)};
        Color color = YELLOW;
        
        particles.push_back(Particle(
            position,
            velocity,
            color,
            Config::Effects::HIT_EFFECT_DURATION,
            0.1f
        ));
    }
}

void ParticleSystem::clear() {
    particles.clear();
}

