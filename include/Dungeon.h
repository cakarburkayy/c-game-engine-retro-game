#ifndef DUNGEON_H
#define DUNGEON_H

#include "raylib.h"
#include "Config.h"
#include <vector>
#include <random>

struct Room {
    Vector3 position;
    float width;
    float depth;
    bool isCleared;
    std::vector<Vector3> enemySpawnPoints;
    std::vector<Vector3> doorPositions;
    
    Room() : position({0, 0, 0}), width(0), depth(0), isCleared(false) {}
    Room(const Vector3& pos, float w, float d) 
        : position(pos), width(w), depth(d), isCleared(false) {}
};

struct Corridor {
    Vector3 start;
    Vector3 end;
    float width;
    
    Corridor(const Vector3& s, const Vector3& e, float w) 
        : start(s), end(e), width(w) {}
};

class Dungeon {
private:
    int currentStage;
    std::vector<Room> rooms;
    std::vector<Corridor> corridors;
    Vector3 startPosition;
    Vector3 bossRoomPosition;
    
    std::mt19937 rng;
    
    void generateRooms(int stage);
    void generateCorridors();
    void connectRooms();
    Room generateRandomRoom(const Vector3& position);
    Vector3 findRoomConnectionPoint(const Room& room1, const Room& room2);
    
public:
    Dungeon();
    ~Dungeon();
    
    void generate(int stage);
    void clear();
    
    const std::vector<Room>& getRooms() const { return rooms; }
    const std::vector<Corridor>& getCorridors() const { return corridors; }
    Vector3 getStartPosition() const { return startPosition; }
    Vector3 getBossRoomPosition() const { return bossRoomPosition; }
    
    Room* getRoomAt(const Vector3& position);
    bool isPositionInRoom(const Vector3& position, const Room& room);
    bool isPositionInCorridor(const Vector3& position, const Corridor& corridor);
    
    int getCurrentStage() const { return currentStage; }
    int getRoomCount() const { return static_cast<int>(rooms.size()); }
    int getClearedRoomCount() const;
};

#endif // DUNGEON_H

