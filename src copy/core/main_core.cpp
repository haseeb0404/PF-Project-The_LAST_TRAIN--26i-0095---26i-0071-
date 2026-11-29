#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>
#include <fstream>
#include <cstdio>

int main() {
    // Player State Primitives
    int playerFloor = 1;
    int playerRoom = 1;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;
    
    char inventory[MAX_INVENTORY_CAPACITY];
    for(int i=0; i<MAX_INVENTORY_CAPACITY; i++){
        inventory[i]=ENT_NONE;
    }
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;

    // Objective State Booleans
    bool objectives[NUM_OBJECTIVES] = { false };

    // Building Connectivity & Entity Parallel Matrices
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { 0 };

    for(int f=0; f<NUM_FLOORS; f++){
        for(int c=0; c<ROOMS_PER_FLOOR-1; c++){
            horizontalConn[f][c]=CONN_NONE;
        }
        for(int r=0; r<ROOMS_PER_FLOOR; r++){
            entityCounts[f][r]=0;
            for(int e=0; e<MAX_ENTITIES_PER_ROOM; e++){
                roomEntities[f][r][e]=ENT_NONE;
            }
        }
    }

    const char* mapFile = "data/building.txt";
    const char* initStateFile = "data/initial-state.txt";

    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts)) {
        std::cerr << "Error: Could not load " << mapFile << "\n";
        return 1;
    }

    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score,
                          inventory, inventoryCount, objectives, emergencyTripsLeft)) {
        std::cerr << "Error: Could not load " << initStateFile << "\n";
        return 1;
    }

    std::ofstream out_check("out/.dir_check");
    if (!out_check.is_open()) {
        std::cerr << "Error: Output folder 'out/' is missing or read-only.\n";
        return 1;
    }
    out_check.close();
    std::remove("out/.dir_check");

    std::cout << "===========================================\n";
    std::cout << " THE LAST TRAIN - SIMULATION INITIALIZED   \n";
    std::cout << "===========================================\n";

    runSimulation(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);

    return 0;
}
