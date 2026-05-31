#ifndef AUDIOMANAGER_H
#define AUDIOMANAGER_H

#include "raylib.h"
#include "Config.h"
#include <string>
#include <unordered_map>

class AudioManager {
private:
    static AudioManager* instance;
    
    std::unordered_map<std::string, Sound> sounds;
    std::unordered_map<std::string, Music> music;
    
    float masterVolume;
    float musicVolume;
    float sfxVolume;
    
    Music currentMusic;
    bool musicLoaded;
    
    AudioManager();
    ~AudioManager();
    
public:
    static AudioManager* getInstance();
    static void destroyInstance();
    
    void initialize();
    void shutdown();
    
    void loadSound(const std::string& name, const std::string& path);
    void loadMusic(const std::string& name, const std::string& path);
    
    void playSound(const std::string& name);
    void playMusic(const std::string& name, bool loop = true);
    void stopMusic();
    
    void setMasterVolume(float volume);
    void setMusicVolume(float volume);
    void setSFXVolume(float volume);
    
    float getMasterVolume() const { return masterVolume; }
    float getMusicVolume() const { return musicVolume; }
    float getSFXVolume() const { return sfxVolume; }
    
    void update(); // Call this every frame to update music stream
};

#endif // AUDIOMANAGER_H

