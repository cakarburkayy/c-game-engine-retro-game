#ifndef INPUT_H
#define INPUT_H

#include "raylib.h"

class Input {
public:
    // Movement
    static bool isMovingForward() { return IsKeyDown(KEY_W); }
    static bool isMovingBackward() { return IsKeyDown(KEY_S); }
    static bool isMovingLeft() { return IsKeyDown(KEY_A); }
    static bool isMovingRight() { return IsKeyDown(KEY_D); }
    static bool isJumping() { return IsKeyPressed(KEY_SPACE); }
    static bool isDashing() { return IsKeyPressed(KEY_LEFT_SHIFT); }
    
    // Combat
    static bool isPrimaryAttack() { return IsMouseButtonDown(MOUSE_BUTTON_LEFT); }
    static bool isPrimaryAttackPressed() { return IsMouseButtonPressed(MOUSE_BUTTON_LEFT); }
    static bool isSecondaryAttack() { return IsMouseButtonDown(MOUSE_BUTTON_RIGHT); }
    static bool isSecondaryAttackPressed() { return IsMouseButtonPressed(MOUSE_BUTTON_RIGHT); }
    static bool isReloading() { return IsKeyPressed(KEY_R); }
    
    // Weapon switching
    static bool switchToWeapon1() { return IsKeyPressed(KEY_ONE); }
    static bool switchToWeapon2() { return IsKeyPressed(KEY_TWO); }
    static bool switchToWeapon3() { return IsKeyPressed(KEY_THREE); }
    
    // Abilities
    static bool useAbilityQ() { return IsKeyPressed(KEY_Q); }
    static bool useAbilityE() { return IsKeyPressed(KEY_E); }
    
    // UI
    static bool openSkillMenu() { return IsKeyPressed(KEY_TAB); }
    static bool pauseGame() { return IsKeyPressed(KEY_ESCAPE); }
    
    // Mouse
    static Vector2 getMouseDelta() {
        return GetMouseDelta();
    }
    
    // Debug (only in debug mode)
    static bool debugGodMode() { 
        #ifdef DEBUG_MODE
        return IsKeyPressed(KEY_F1);
        #else
        return false;
        #endif
    }
    
    static bool debugNoclip() { 
        #ifdef DEBUG_MODE
        return IsKeyPressed(KEY_F2);
        #else
        return false;
        #endif
    }
    
    static bool debugGiveWeapons() { 
        #ifdef DEBUG_MODE
        return IsKeyPressed(KEY_F3);
        #else
        return false;
        #endif
    }
    
    static bool debugReloadAssets() { 
        #ifdef DEBUG_MODE
        return IsKeyPressed(KEY_F5);
        #else
        return false;
        #endif
    }
};

#endif // INPUT_H

