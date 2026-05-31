#ifndef SETTINGS_H
#define SETTINGS_H

#include "Config.h"
#include <string>

class Settings {
private:
    static Settings* instance;
    
    float masterVolume;
    float musicVolume;
    float sfxVolume;
    float mouseSensitivity;
    int screenWidth;
    int screenHeight;
    bool fullscreen;
    
    Settings();
    ~Settings();
    
public:
    static Settings* getInstance();
    static void destroyInstance();
    
    void load();
    void save();
    void resetToDefaults();
    
    // Getters
    float getMasterVolume() const { return masterVolume; }
    float getMusicVolume() const { return musicVolume; }
    float getSFXVolume() const { return sfxVolume; }
    float getMouseSensitivity() const { return mouseSensitivity; }
    int getScreenWidth() const { return screenWidth; }
    int getScreenHeight() const { return screenHeight; }
    bool getFullscreen() const { return fullscreen; }
    
    // Setters
    void setMasterVolume(float vol) { masterVolume = vol; }
    void setMusicVolume(float vol) { musicVolume = vol; }
    void setSFXVolume(float vol) { sfxVolume = vol; }
    void setMouseSensitivity(float sens) { mouseSensitivity = sens; }
    void setScreenWidth(int w) { screenWidth = w; }
    void setScreenHeight(int h) { screenHeight = h; }
    void setFullscreen(bool fs) { fullscreen = fs; }
};

#endif // SETTINGS_H

