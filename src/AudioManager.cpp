#include "AudioManager.h"
#include "Config.h"
#include "Logger.h"

AudioManager* AudioManager::instance = nullptr;

AudioManager::AudioManager() 
    : masterVolume(Config::Audio::MASTER_VOLUME),
      musicVolume(Config::Audio::MUSIC_VOLUME),
      sfxVolume(Config::Audio::SFX_VOLUME),
      musicLoaded(false) {
}

AudioManager::~AudioManager() {
    shutdown();
}

AudioManager* AudioManager::getInstance() {
    if (!instance) {
        instance = new AudioManager();
    }
    return instance;
}

void AudioManager::destroyInstance() {
    if (instance) {
        delete instance;
        instance = nullptr;
    }
}

void AudioManager::initialize() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        LOG_WARNING("Audio device not ready. Audio will be disabled.");
        return;
    }
    LOG_INFO("Audio system initialized");
}

void AudioManager::shutdown() {
    // Unload all sounds
    for (auto& pair : sounds) {
        UnloadSound(pair.second);
    }
    sounds.clear();
    
    // Unload all music
    for (auto& pair : music) {
        UnloadMusicStream(pair.second);
    }
    music.clear();
    
    CloseAudioDevice();
}

void AudioManager::loadSound(const std::string& name, const std::string& path) {
    Sound sound = LoadSound(path.c_str());
    if (sound.frameCount > 0) {
        sounds[name] = sound;
        SetSoundVolume(sound, sfxVolume * masterVolume);
        LOG_INFO("Loaded sound: " + name);
    } else {
        LOG_WARNING("Failed to load sound: " + path);
    }
}

void AudioManager::loadMusic(const std::string& name, const std::string& path) {
    Music mus = LoadMusicStream(path.c_str());
    if (mus.frameCount > 0) {
        music[name] = mus;
        SetMusicVolume(mus, musicVolume * masterVolume);
        LOG_INFO("Loaded music: " + name);
    } else {
        LOG_WARNING("Failed to load music: " + path);
    }
}

void AudioManager::playSound(const std::string& name) {
    auto it = sounds.find(name);
    if (it != sounds.end()) {
        PlaySound(it->second);
    }
}

void AudioManager::playMusic(const std::string& name, bool loop) {
    auto it = music.find(name);
    if (it != music.end()) {
        if (musicLoaded) {
            StopMusicStream(currentMusic);
        }
        currentMusic = it->second;
        PlayMusicStream(currentMusic);
        if (loop) {
            // Music will loop automatically in update()
        }
        musicLoaded = true;
        LOG_INFO("Playing music: " + name);
    }
}

void AudioManager::stopMusic() {
    if (musicLoaded) {
        StopMusicStream(currentMusic);
        musicLoaded = false;
    }
}

void AudioManager::setMasterVolume(float volume) {
    masterVolume = volume;
    // Update all sounds and music volumes
    for (auto& pair : sounds) {
        SetSoundVolume(pair.second, sfxVolume * masterVolume);
    }
    for (auto& pair : music) {
        SetMusicVolume(pair.second, musicVolume * masterVolume);
    }
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume = volume;
    if (musicLoaded) {
        SetMusicVolume(currentMusic, musicVolume * masterVolume);
    }
}

void AudioManager::setSFXVolume(float volume) {
    sfxVolume = volume;
    for (auto& pair : sounds) {
        SetSoundVolume(pair.second, sfxVolume * masterVolume);
    }
}

void AudioManager::update() {
    if (musicLoaded) {
        UpdateMusicStream(currentMusic);
        
        // Auto-loop music
        if (IsMusicStreamPlaying(currentMusic) == false) {
            PlayMusicStream(currentMusic);
        }
    }
}

