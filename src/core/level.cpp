#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>
#include <iostream>
#include <cstdlib>


// extra function/ in this file only
int textLength(const char* text) {
    int len = 0;
    while (text[len] != '\0') {
        len++;
    }
    return len;
}

// extra funstion/ in this file only
void removeLineEnding(char* line) {
    int len = textLength(line);
    while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
        line[len - 1] = '\0';
        len--;
    }
}

// extra function/ in this file only
bool isGameObject(char ch) {
    if (ch == ENT_MASTER_KEY || ch == ENT_ENERGY_PACK ||
        ch == ENT_EMERGENCY_TOOLKIT || ch == ENT_CLUE_4 ||
        ch == ENT_FUSE || ch == ENT_CAT ||
        ch == ENT_CONTROL_PANEL || ch == ENT_LIFT_PASS ||
        ch == ENT_PASSENGER || ch == ENT_MEDICAL_KIT ||
        ch == ENT_EMERGENCY_CARD || ch == ENT_CLUE_2 ||
        ch == ENT_CLUE_7 || ch == ENT_CABINET_TRAIN_KEY ||
        ch == ENT_CAT_CARRIER || ch == ENT_OBSERVATION_TOKEN) {
        return true;
    }
    return false;
}

// Loading the building map from data/building.txt
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    if(filename==nullptr){
        return false;
    }
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "Error: Could not open map file: " << filename << "\n";
        return false;
    }

    // Clearing all arrays before filling them
    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) {
            horizontalConn[f - 1][c] = CONN_NONE;
        }
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            entityCounts[f - 1][r - 1] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                roomEntities[f - 1][r - 1][e] = ENT_NONE;
            }
        }
    }

    // sirf pehlay 17  line hi read krnay hn
    char lines[17][MAX_LINE_LEN];
    int totalRead = 0;
    while (totalRead < 17 && file.getline(lines[totalRead], MAX_LINE_LEN)) {
        removeLineEnding(lines[totalRead]);
        totalRead++;
    }
    file.close();

    if (totalRead < 17) {
        std::cout << "Error: Map file is incomplete.\n";
        return false;
    }

    // line no where each floor exist
    int floorLines[NUM_FLOORS] = { 14, 11, 8, 5, 2 };

    // column no where room connection happens
    int doorCols[3] = { 20, 32, 44 };

    for (int floor = 1; floor <= NUM_FLOORS; floor++) {
        int headerRow = floorLines[floor - 1];
        int itemRow = headerRow + 1;

        int headerLen = textLength(lines[headerRow]);
        int itemLen = textLength(lines[itemRow]);

        // reading horizontal connection
        for (int c = 0; c < 3; c++) {
            int col = doorCols[c];
            char symbol = CONN_NONE;
            if (col < headerLen) {
                symbol = lines[headerRow][col];
            }

            // lift 1 exception for floor 1 and 2
            if ((floor == 1 || floor == 2) && c == 1) {
                horizontalConn[floor - 1][c] = CONN_NONE;
            } else if (symbol == CONN_DOOR || symbol == CONN_WINDOW ||
                       symbol == CONN_LOCKED_DOOR || symbol == CONN_SOLID_WALL) {
                horizontalConn[floor - 1][c] = symbol;
            } else {
                horizontalConn[floor - 1][c] = CONN_NONE;
            }
        }

        // filling the roomEntities 3D array
        for (int col = 9; col < itemLen && col <= 55; col++) {
            char ch = lines[itemRow][col];
            if (!isGameObject(ch)) {
                continue;
            }

            int room = 0;
            if (col >= 9 && col <= 19) {
                room = 1;
            } else if (col >= 21 && col <= 31) {
                room = 2;
            } else if (col >= 33 && col <= 43) {
                room = 3;
            } else if (col >= 45 && col <= 55) {
                room = 4;
            }

            if (room >= 1 && room <= ROOMS_PER_FLOOR) {
                int count = entityCounts[floor - 1][room - 1];
                if (count < MAX_ENTITIES_PER_ROOM) {
                    roomEntities[floor - 1][room - 1][count] = ch;
                    entityCounts[floor - 1][room - 1] = count + 1;
                }
            }
        }
    }

    // F1-R4 should contain 2 energy pack
    // but till now it only contain 1 so 2nd one is added now
    int countF1R4 = entityCounts[1 - 1][4 - 1];
    if (countF1R4 < MAX_ENTITIES_PER_ROOM) {
        roomEntities[1 - 1][4 - 1][countF1R4] = ENT_ENERGY_PACK;
        entityCounts[1 - 1][4 - 1] = countF1R4 + 1;
    }

    return true;
}

// name of item according the lagend in building.txt
const char* getEntityName(char entitySymbol) {
    if (entitySymbol == ENT_MASTER_KEY)        
      return "Master Key";
    if (entitySymbol == ENT_ENERGY_PACK)       
      return "Energy Pack";
    if (entitySymbol == ENT_EMERGENCY_TOOLKIT) 
      return "Emergency Toolkit";
    if (entitySymbol == ENT_CLUE_4)            
      return "Clue Digit 4";
    if (entitySymbol == ENT_FUSE)              
      return "Fuse";
    if (entitySymbol == ENT_CAT)               
      return "Stranded Cat";
    if (entitySymbol == ENT_CONTROL_PANEL)     
      return "Control Panel";
    if (entitySymbol == ENT_LIFT_PASS)         
      return "Lift Pass";
    if (entitySymbol == ENT_PASSENGER)         
      return "Injured Passenger";
    if (entitySymbol == ENT_MEDICAL_KIT)       
      return "Medical Kit";
    if (entitySymbol == ENT_EMERGENCY_CARD)    
      return "Emergency Access Card";
    if (entitySymbol == ENT_CLUE_2)            
      return "Clue Digit 2";
    if (entitySymbol == ENT_CLUE_7)            
      return "Clue Digit 7";
    if (entitySymbol == ENT_CABINET_TRAIN_KEY) 
      return "Cabinet / Train Key";
    if (entitySymbol == ENT_CAT_CARRIER)       
      return "Cat Carrier";
    if (entitySymbol == ENT_OBSERVATION_TOKEN) 
      return "Observation Token";
    return "Unknown";
}

// Load initial player stats and objectives from data/initial-state.txt
bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    if(filename==nullptr){
        return false;
    }
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cout << "Error: Could not open initial state file: " << filename << "\n";
        return false;
    }

    // Setting default starting values
    playerFloor = 1;
    playerRoom = 1;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) {
        inventory[i] = ENT_NONE;
    }
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        objectives[i] = false;
    }

    char line[MAX_LINE_LEN];
    while (file.getline(line, MAX_LINE_LEN)) {
        removeLineEnding(line);
        trimWhitespace(line);

        if (line[0] == '\0') {
            continue; // Skip empty lines
        }

        // Find where the ':' character is
        int colonPos = -1;
        int len = textLength(line);
        for (int i = 0; i < len; i++) {
            if (line[i] == ':') {
                colonPos = i;
                break;
            }
        }
        if (colonPos == -1) {
            continue;
        }

        // Split the line into key (before ':') and val (after ':')
        char key[MAX_LINE_LEN];
        char val[MAX_LINE_LEN];

        for (int i = 0; i < colonPos; i++) {
            key[i] = line[i];
        }
        key[colonPos] = '\0';

        int vIndex = 0;
        for (int i = colonPos + 1; i < len; i++) {
            val[vIndex++] = line[i];
        }
        val[vIndex] = '\0';

        trimWhitespace(key);
        trimWhitespace(val);

        // Apply values to the matching game variable
        if (stringEquals(key, "INITIAL_ENERGY")) {
            energy = clampInt(std::atoi(val), 0, MAX_ENERGY);//atoi:stands for ASCII to Integer (from <cstdlib>).
        } else if (stringEquals(key, "INITIAL_TIME")) {
            time = clampInt(std::atoi(val), 0, MAX_TIME);
        } else if (stringEquals(key, "INITIAL_SCORE")) {
            score = std::atoi(val);
        } else if (stringEquals(key, "MAX_TIME") || stringEquals(key, "MAX_ENERGY")) {
            // Skip so config.h (MAX_TIME = 100) because pdf file ma time aur energy 0-100 clamp kraha hn
            continue;
        } else if (stringEquals(key, "INITIAL_INVENTORY")) {
            if (!stringEquals(val, "NONE")) {
                for (int i = 0; val[i] != '\0' && inventoryCount < MAX_INVENTORY_CAPACITY; i++) {
                    if (isGameObject(val[i])) {
                        inventory[inventoryCount++] = val[i];
                    }
                }
            }
        } else if (stringEquals(key, "PASSENGER_RESCUED")) {
            objectives[OBJ_PASSENGER_RESCUED] = stringEquals(val, "YES");
        } else if (stringEquals(key, "CAT_RESCUED")) {
            objectives[OBJ_CAT_SECURED] = stringEquals(val, "YES");
        } else if (stringEquals(key, "CABINET_UNLOCKED")) {
            objectives[OBJ_CABINET_UNLOCKED] = stringEquals(val, "YES");
        } else if (stringEquals(key, "TRAIN_KEY_COLLECTED")) {
            objectives[OBJ_TRAIN_KEY] = stringEquals(val, "YES");
        } else if (stringEquals(key, "FUSE_INSTALLED")) {
            objectives[OBJ_FUSE_INSTALLED] = stringEquals(val, "YES");
        } else if (stringEquals(key, "LIFT_PASS_COLLECTED")) {
            objectives[OBJ_LIFT_PASS] = stringEquals(val, "YES");
        } else if (stringEquals(key, "TRAIN_PREPARED")) {
            objectives[OBJ_TRAIN_PREPARED] = stringEquals(val, "YES");
        }
    }

    file.close();
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (startFloor < 1 || startFloor > NUM_FLOORS ||
        startRoom < 1 || startRoom > ROOMS_PER_FLOOR) {
        return false;
    }

    bool* visited = new bool[TOTAL_ROOMS];
    int* queueF = new int[TOTAL_ROOMS];
    int* queueR = new int[TOTAL_ROOMS];

    for (int i = 0; i < TOTAL_ROOMS; i++) {
        visited[i] = false;
    }

    int front = 0;
    int back = 0;

    int startIndex = (startFloor - 1) * ROOMS_PER_FLOOR + (startRoom - 1);
    visited[startIndex] = true;
    queueF[back] = startFloor;
    queueR[back] = startRoom;
    back++;

    int reachableRooms = 0;

    while (front < back) {
        int currF = queueF[front];
        int currR = queueR[front];
        front++;
        reachableRooms++;

        for (int nextF = 1; nextF <= NUM_FLOORS; nextF++) {
            for (int nextR = 1; nextR <= ROOMS_PER_FLOOR; nextR++) {
                int nextIndex = (nextF - 1) * ROOMS_PER_FLOOR + (nextR - 1);
                if (visited[nextIndex]) {
                    continue;
                }

                char connType = CONN_NONE;
                if (isDirectlyConnected(currF, currR, nextF, nextR, horizontalConn, connType)) {
                    if (connType != CONN_NONE && connType != CONN_SOLID_WALL) {
                        visited[nextIndex] = true;
                        queueF[back] = nextF;
                        queueR[back] = nextR;
                        back++;
                    }
                }
            }
        }
    }

    delete[] visited;
    visited = nullptr;

    delete[] queueF;
    queueF = nullptr;

    delete[] queueR;
    queueR = nullptr;

    return reachableRooms >= 1;
}