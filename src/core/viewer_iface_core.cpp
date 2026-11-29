#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <cstdio>

void renderDashboard(int player_floor, int player_room, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                     int emergency_trips_left) {
    printHeader("THE LAST TRAIN - PLAYER DASHBOARD");
    std::cout << "Location : F" << player_floor << "-R" << player_room
              << " | Emergency Trips: " << emergency_trips_left << "\n";
    std::cout << "Energy   : " << energy << "/" << MAX_ENERGY
              << " | Time: " << time << "/" << MAX_TIME
              << " | Score: " << score << "\n";
    std::cout << "Inventory (" << inventory_count << "/" << MAX_INVENTORY_CAPACITY << "): ";
    if (inventory_count <= 0) {
        std::cout << "Empty";
    } else {
        for (int i = 0; i < inventory_count; i++) {
            char sym = inventory[i];
            std::cout << "[" << sym << " " << getEntityName(sym) << "]";
            if (i < inventory_count - 1) {
                std::cout << ", ";
            }
        }
    }
    std::cout << "\n------------------------------------------------------\n";
}

void renderRoomDetails(int floor, int room,
                       const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entity_count) {
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR) {
        std::cout << "Invalid room.\n";
        return;
    }
    std::cout << "Room F" << floor << "-R" << room << " Contents: ";
    if (entity_count <= 0) {
        std::cout << "Empty\n";
        return;
    }
    std::cout << "\n";
    for (int i = 0; i < entity_count && i < MAX_ENTITIES_PER_ROOM; i++) {
        char sym = room_entities[floor - 1][room - 1][i];
        std::cout << "  - (" << sym << ") " << getEntityName(sym) << "\n";
    }
}

void renderAsciiBuilding(int player_floor, int player_room) {
    printHeader("BUILDING MAP ([YOU] = YOUR LOCATION)");
    char side_doors[NUM_FLOORS][ROOMS_PER_FLOOR - 1] = {
        { 'W', '|', 'D' },
        { 'D', '|', 'D' },
        { 'L', 'W', 'D' },
        { 'W', '#', 'D' },
        { 'D', 'D', 'W' }
    };

    std::cout << "     +----------+----------+----------+----------+\n";
    for (int f = NUM_FLOORS; f >= 1; f--) {
        std::cout << "     |";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            std::cout << "  F" << f << "-R" << r << "   ";
            if (r < ROOMS_PER_FLOOR) {
                std::cout << side_doors[f - 1][r - 1];
            }
        }
        std::cout << "|";
        if (f == 5 || f == 4 || f == 2) {
            std::cout << " <-- Lift 2";
        } else if (f == 1) {
            std::cout << " <-- Lift 1 (R2/R3 -> F2)";
        }
        std::cout << "\n     |";

        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            if (f == player_floor && r == player_room) {
                std::cout << "  [YOU]   ";
            } else {
                std::cout << "          ";
            }
            if (r < ROOMS_PER_FLOOR) {
                std::cout << "|";
            }
        }
        std::cout << "|\n";

        if (f == 5) {
            std::cout << "S3 --+----------+----------+----------+----------+\n";
        } else if (f == 3) {
            std::cout << "S2 --+----------+----------+----------+----------+\n";
        } else if (f == 2) {
            std::cout << "S1 --+----------+----------+----------+----------+\n";
        } else {
            std::cout << "     +----------+----------+----------+----------+\n";
        }
    }
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    const char* task_names[NUM_OBJECTIVES] = {
        "Collect Master Key (<)",
        "Find Clue Digit 4 (F3-R2)",
        "Find Clue Digit 2 (F4-R3)",
        "Find Clue Digit 7 (F5-R1)",
        "Unlock Cabinet (Code 427)",
        "Get Train Key (^)",
        "Collect Fuse (*)",
        "Install Fuse in Panel (;)",
        "Collect Lift Pass (()",
        "Activate Lift 2",
        "Rescue Passenger (F4-R1)",
        "Collect Cat Carrier (@)",
        "Secure Stranded Cat (F3-R3)",
        "Prepare Last Train (F5-R2)",
        "Mission Won",
        "Mission Failed"
    };

    printHeader("MISSION OBJECTIVES");
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (objectives[i]) {
            std::cout << " [X] " << task_names[i] << "\n";
        } else {
            std::cout << " [ ] " << task_names[i] << "\n";
        }
    }
    std::cout << "------------------------------------------------------\n";
}

bool readSafeLine(char buffer[], int max_len) {
    if (buffer == nullptr || max_len <= 1) {
        return false;
    }
    if (!std::cin.getline(buffer, max_len)) {
        buffer[0] = '\0';
        return false;
    }

    int str_len = 0;
    while (buffer[str_len] != '\0') {
        str_len++;
    }
    while (str_len > 0 && (buffer[str_len - 1] == '\r' || buffer[str_len - 1] == '\n')) {
        buffer[str_len - 1] = '\0';
        str_len--;
    }

    for (int i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] >= 'A' && buffer[i] <= 'Z') {
            buffer[i] = char(buffer[i] + 32);
        }
    }

    trimWhitespace(buffer);
    return true;
}

bool readOneInt(const char* line, int& idx, int& out_num) {
    while (line[idx] == ' ' || line[idx] == '\t') {
        idx++;
    }
    int sign = 1;
    if (line[idx] == '-' || line[idx] == '+') {
        if (line[idx] == '-') sign = -1;
        idx++;
    }
    if (line[idx] < '0' || line[idx] > '9') {
        return false;
    }
    int num = 0;
    while (line[idx] >= '0' && line[idx] <= '9') {
        if (num > 100000) return false;
        num = num * 10 + (line[idx] - '0');
        idx++;
    }
    out_num = sign * num;
    return true;
}

bool parseTwoInts(const char* line, int& first_num, int& second_num) {
    if (line == nullptr) {
        return false;
    }
    int idx = 0;
    int num1 = 0;
    int num2 = 0;

    if (!readOneInt(line, idx, num1)) {
        return false;
    }
    if (line[idx] != ' ' && line[idx] != '\t') {
        return false;
    }
    if (!readOneInt(line, idx, num2)) {
        return false;
    }
    while (line[idx] == ' ' || line[idx] == '\t') {
        idx++;
    }
    if (line[idx] != '\0') {
        return false;
    }

    first_num = num1;
    second_num = num2;
    return true;
}