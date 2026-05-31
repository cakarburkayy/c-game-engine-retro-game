#include "Dungeon.h"
#include "Config.h"
#include "Logger.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>

Dungeon::Dungeon() : currentStage(1), rng(std::random_device{}()) {
}

Dungeon::~Dungeon() {
}

void Dungeon::generate(int stage) {
    currentStage = stage;
    clear();
    
    LOG_INFO("Generating dungeon for stage " + std::to_string(stage));
    generateRooms(stage);
    generateCorridors();
    connectRooms();
    
    if (!rooms.empty()) {
        startPosition = rooms[0].position;
        bossRoomPosition = rooms.back().position;
    }
    
    LOG_INFO("Dungeon generated with " + std::to_string(rooms.size()) + " rooms");
}

void Dungeon::clear() {
    rooms.clear();
    corridors.clear();
}

void Dungeon::generateRooms(int stage) {
    std::uniform_int_distribution<int> roomCountDist(
        Config::Dungeon::MIN_ROOMS_PER_STAGE,
        Config::Dungeon::MAX_ROOMS_PER_STAGE
    );
    
    std::uniform_real_distribution<float> roomSizeDist(
        Config::Dungeon::MIN_ROOM_SIZE,
        Config::Dungeon::MAX_ROOM_SIZE
    );
    
    int roomCount = roomCountDist(rng);
    float spacing = Config::Dungeon::MAX_ROOM_SIZE * 1.5f;
    
    // Generate rooms in a grid-like pattern
    int gridSize = static_cast<int>(std::ceil(std::sqrt(roomCount)));
    int roomIndex = 0;
    
    for (int x = 0; x < gridSize && roomIndex < roomCount; x++) {
        for (int z = 0; z < gridSize && roomIndex < roomCount; z++) {
            Vector3 position = {
                x * spacing,
                0.0f,
                z * spacing
            };
            
            float width = roomSizeDist(rng);
            float depth = roomSizeDist(rng);
            
            Room room = generateRandomRoom(position);
            room.width = width;
            room.depth = depth;
            
            // Generate enemy spawn points
            int enemyCount = 0;
            if (stage == 1) {
                enemyCount = Config::Dungeon::STAGE1_MIN_ENEMIES + 
                            (roomIndex % (Config::Dungeon::STAGE1_MAX_ENEMIES - Config::Dungeon::STAGE1_MIN_ENEMIES + 1));
            } else if (stage == 2) {
                enemyCount = Config::Dungeon::STAGE2_MIN_ENEMIES + 
                            (roomIndex % (Config::Dungeon::STAGE2_MAX_ENEMIES - Config::Dungeon::STAGE2_MIN_ENEMIES + 1));
            } else {
                enemyCount = Config::Dungeon::STAGE3_MIN_ENEMIES + 
                            (roomIndex % (Config::Dungeon::STAGE3_MAX_ENEMIES - Config::Dungeon::STAGE3_MIN_ENEMIES + 1));
            }
            
            // Distribute spawn points in room - leave 2 unit margin from walls
            float margin = 2.0f;
            float spawnMinX = -width/2 + margin;
            float spawnMaxX = width/2 - margin;
            float spawnMinZ = -depth/2 + margin;
            float spawnMaxZ = depth/2 - margin;
            
            // Ensure valid spawn range
            if (spawnMinX >= spawnMaxX) { spawnMinX = -1.0f; spawnMaxX = 1.0f; }
            if (spawnMinZ >= spawnMaxZ) { spawnMinZ = -1.0f; spawnMaxZ = 1.0f; }
            
            std::uniform_real_distribution<float> spawnXDist(spawnMinX, spawnMaxX);
            std::uniform_real_distribution<float> spawnZDist(spawnMinZ, spawnMaxZ);
            
            for (int i = 0; i < enemyCount; i++) {
                Vector3 spawnPoint = {
                    position.x + spawnXDist(rng),
                    0.0f,
                    position.z + spawnZDist(rng)
                };
                room.enemySpawnPoints.push_back(spawnPoint);
            }
            
            rooms.push_back(room);
            roomIndex++;
        }
    }
    
    // Mark first room as starting room, last as boss room
    if (!rooms.empty()) {
        rooms[0].isCleared = false; // Starting room
    }
}

Room Dungeon::generateRandomRoom(const Vector3& position) {
    std::uniform_real_distribution<float> sizeDist(
        Config::Dungeon::MIN_ROOM_SIZE,
        Config::Dungeon::MAX_ROOM_SIZE
    );
    
    float width = sizeDist(rng);
    float depth = sizeDist(rng);
    
    Room room(position, width, depth);
    return room;
}

void Dungeon::generateCorridors() {
    // Generate corridors between adjacent rooms
    for (size_t i = 0; i < rooms.size() - 1; i++) {
        Vector3 connectionPoint = findRoomConnectionPoint(rooms[i], rooms[i + 1]);
        Vector3 endPoint = findRoomConnectionPoint(rooms[i + 1], rooms[i]);
        
        Corridor corridor(connectionPoint, endPoint, Config::Dungeon::CORRIDOR_WIDTH);
        corridors.push_back(corridor);
        
        // Add door positions
        rooms[i].doorPositions.push_back(connectionPoint);
        rooms[i + 1].doorPositions.push_back(endPoint);
    }
}

Vector3 Dungeon::findRoomConnectionPoint(const Room& room1, const Room& room2) {
    // Find the closest edge point between two rooms
    Vector3 dir = Vector3Subtract(room2.position, room1.position);
    dir = Vector3Normalize(dir);
    
    // Calculate edge point on room1
    float halfWidth = room1.width / 2.0f;
    float halfDepth = room1.depth / 2.0f;
    
    Vector3 edgePoint = room1.position;
    
    if (std::abs(dir.x) > std::abs(dir.z)) {
        // Connect on X axis
        edgePoint.x += (dir.x > 0) ? halfWidth : -halfWidth;
    } else {
        // Connect on Z axis
        edgePoint.z += (dir.z > 0) ? halfDepth : -halfDepth;
    }
    
    return edgePoint;
}

void Dungeon::connectRooms() {
    // Rooms are already connected via corridors
    // This function can be extended for more complex connections
}

Room* Dungeon::getRoomAt(const Vector3& position) {
    for (auto& room : rooms) {
        if (isPositionInRoom(position, room)) {
            return &room;
        }
    }
    return nullptr;
}

bool Dungeon::isPositionInRoom(const Vector3& position, const Room& room) {
    float halfWidth = room.width / 2.0f;
    float halfDepth = room.depth / 2.0f;
    
    return (position.x >= room.position.x - halfWidth &&
            position.x <= room.position.x + halfWidth &&
            position.z >= room.position.z - halfDepth &&
            position.z <= room.position.z + halfDepth);
}

bool Dungeon::isPositionInCorridor(const Vector3& position, const Corridor& corridor) {
    Vector3 dir = Vector3Subtract(corridor.end, corridor.start);
    float length = Vector3Length(dir);
    dir = Vector3Normalize(dir);
    
    Vector3 toPos = Vector3Subtract(position, corridor.start);
    float projection = Vector3DotProduct(toPos, dir);
    
    if (projection < 0 || projection > length) {
        return false;
    }
    
    Vector3 closestPoint = Vector3Add(corridor.start, Vector3Scale(dir, projection));
    float distance = Vector3Distance(position, closestPoint);
    
    return distance <= corridor.width / 2.0f;
}

int Dungeon::getClearedRoomCount() const {
    int count = 0;
    for (const auto& room : rooms) {
        if (room.isCleared) {
            count++;
        }
    }
    return count;
}

