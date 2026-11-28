#include "logger.h"
#include <fstream>
#include <iostream>
#include <cstdio>
#include <cstring>

const int MAX_SCORE=520;

bool isValidSavedSymbol(char ch) {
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

bool readCleanLine(std::ifstream& file, char line[MAX_LINE_LEN]) {
    if (!file.getline(line, MAX_LINE_LEN)) {
        return false;
    }
    int len = int(std::strlen(line));
    while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == '\n')) {
        line[len - 1] = '\0';
        len--;
    }
    return true;
}

//Save current game snapshot to out/savegame.txt
bool saveGameStateToFile(const char* filename,
                         int player_floor, int player_room,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventory_count,
                         const bool objectives[NUM_OBJECTIVES], int emergency_trips_left,
                         const char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (filename == nullptr) {
        return false;
    }
    std::ofstream out_file(filename);
    if (!out_file.is_open()) {
        std::cout << "Error: Could not open save file for writing: " << filename << "\n";
        return false;
    }

    out_file << "PLAYER_FLOOR: " << player_floor << "\n";
    out_file << "PLAYER_ROOM: " << player_room << "\n";
    out_file << "ENERGY: " << energy << "\n";
    out_file << "TIME: " << time << "\n";
    out_file << "SCORE: " << score << "\n";
    out_file << "EMERGENCY_TRIPS: " << emergency_trips_left << "\n";
    out_file << "INVENTORY_COUNT: " << inventory_count << "\n";

    out_file << "INVENTORY: ";
    if (inventory_count <= 0) {
        out_file << "NONE";
    } else {
        for (int i = 0; i < inventory_count; i++) {
            out_file << inventory[i];
        }
    }
    out_file << "\n";

    out_file << "OBJECTIVES: ";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        out_file << (objectives[i] ? '1' : '0');
    }
    out_file << "\n";

    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            int count = entity_counts[f - 1][r - 1];
            out_file << "ROOM_F" << f << "_R" << r << ": " << count << " ";
            if (count <= 0) {
                out_file << "NONE";
            } else {
                for (int e = 0; e < count; e++) {
                    out_file << room_entities[f - 1][r - 1][e];
                }
            }
            out_file << "\n";
        }
    }

    out_file.close();
    return true;
}

//Load and strictly validate savegame.txt before applying state
bool loadGameStateFromFile(const char* filename,
                           int& player_floor, int& player_room,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventory_count,
                           bool objectives[NUM_OBJECTIVES], int& emergency_trips_left,
                           char room_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entity_counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (filename == nullptr) {
        return false;
    }
    std::ifstream in_file(filename);
    if (!in_file.is_open()) {
        std::cout << "Error: Could not open save file: " << filename << "\n";
        return false;
    }

    int tmp_floor = 0, tmp_room = 0, tmp_energy = 0, tmp_time = 0;
    int tmp_score = 0, tmp_trips = 0, tmp_inv_count = 0;
    char tmp_inv[MAX_INVENTORY_CAPACITY];
    bool tmp_obj[NUM_OBJECTIVES];
    char tmp_entities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tmp_counts[NUM_FLOORS][ROOMS_PER_FLOOR];

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) 
        tmp_inv[i] = ENT_NONE;
    for (int i = 0; i < NUM_OBJECTIVES; i++) 
        tmp_obj[i] = false;
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            tmp_counts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) tmp_entities[f][r][e] = ENT_NONE;
        }
    }

    char line[MAX_LINE_LEN];
    char extra = '\0';

    if (!readCleanLine(in_file, line) || std::sscanf(line, "PLAYER_FLOOR: %d %c", &tmp_floor, &extra) != 1) 
        return false;
    if (!readCleanLine(in_file, line) || std::sscanf(line, "PLAYER_ROOM: %d %c", &tmp_room, &extra) != 1) 
        return false;
    if (!readCleanLine(in_file, line) || std::sscanf(line, "ENERGY: %d %c", &tmp_energy, &extra) != 1) 
        return false;
    if (!readCleanLine(in_file, line) || std::sscanf(line, "TIME: %d %c", &tmp_time, &extra) != 1) 
        return false;
    if (!readCleanLine(in_file, line) || std::sscanf(line, "SCORE: %d %c", &tmp_score, &extra) != 1) 
        return false;
    if (!readCleanLine(in_file, line) || std::sscanf(line, "EMERGENCY_TRIPS: %d %c", &tmp_trips, &extra) != 1) 
        return false;
    if (!readCleanLine(in_file, line) || std::sscanf(line, "INVENTORY_COUNT: %d %c", &tmp_inv_count, &extra) != 1) 
        return false;

    if (tmp_floor < 1 || tmp_floor > NUM_FLOORS) 
        return false;
    if (tmp_room < 1 || tmp_room > ROOMS_PER_FLOOR) 
        return false;
    if (tmp_energy < 0 || tmp_energy > MAX_ENERGY) 
        return false;
    if (tmp_time < 0 || tmp_time > MAX_TIME) 
        return false;
    if (tmp_score < 0 || tmp_score > MAX_SCORE) 
        return false;
    if (tmp_trips < 0 || tmp_trips > 3) 
        return false;
    if (tmp_inv_count < 0 || tmp_inv_count > MAX_INVENTORY_CAPACITY) 
            return false;

    char token[MAX_LINE_LEN];
    if (!readCleanLine(in_file, line) || std::sscanf(line, "INVENTORY: %255s %c", token, &extra) != 1) 
        return false;
    if (tmp_inv_count == 0) {
        if (std::strcmp(token, "NONE") != 0) 
            return false;
    } else {
        if (int(std::strlen(token)) != tmp_inv_count) 
            return false;
        for (int i = 0; i < tmp_inv_count; i++) {
            if (!isValidSavedSymbol(token[i])) 
                return false;
            tmp_inv[i] = token[i];
        }
    }

    if (!readCleanLine(in_file, line) || std::sscanf(line, "OBJECTIVES: %255s %c", token, &extra) != 1) 
        return false;
    if (int(std::strlen(token)) != NUM_OBJECTIVES) 
        return false;
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (token[i] == '1') 
            tmp_obj[i] = true;
        else if (token[i] == '0') 
            tmp_obj[i] = false;
        else 
            return false;
    }

    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            int file_f = 0, file_r = 0, count = 0;
            if (!readCleanLine(in_file, line)) 
                return false;
            if (std::sscanf(line, "ROOM_F%d_R%d: %d %255s %c", &file_f, &file_r, &count, token, &extra) != 4) 
                return false;
            if (file_f != f || file_r != r) 
                return false;
            if (count < 0 || count > MAX_ENTITIES_PER_ROOM) 
                return false;

            if (count == 0) {
                if (std::strcmp(token, "NONE") != 0) 
                    return false;
            } else {
                if (int(std::strlen(token)) != count) 
                    return false;
                for (int e = 0; e < count; e++) {
                    if (!isValidSavedSymbol(token[e])) 
                        return false;
                    tmp_entities[f - 1][r - 1][e] = token[e];
                }
            }
            tmp_counts[f - 1][r - 1] = count;
        }
    }

    if (readCleanLine(in_file, line)) 
        return false;
    in_file.close();

    player_floor = tmp_floor;
    player_room = tmp_room;
    energy = tmp_energy;
    time = tmp_time;
    score = tmp_score;
    emergency_trips_left = tmp_trips;
    inventory_count = tmp_inv_count;

    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) 
        inventory[i] = tmp_inv[i];
    for (int i = 0; i < NUM_OBJECTIVES; i++) 
        objectives[i] = tmp_obj[i];
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entity_counts[f][r] = tmp_counts[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) {
                room_entities[f][r][e] = tmp_entities[f][r][e];
            }
        }
    }
    return true;
}

//Write final victory/defeat report and session audit log
void writeGameSummaryReport(const char* filename,
                            int score, int remaining_energy, int remaining_time,
                            const bool objectives[NUM_OBJECTIVES],
                            const char action_log[][MAX_LINE_LEN], int action_count) {
    if (filename == nullptr) {
        return;
    }
    std::ofstream report(filename);
    if (!report.is_open()) {
        std::cout << "Error: Could not write summary report: " << filename << "\n";
        return;
    }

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

    report << "======================================================\n";
    report << "           THE LAST TRAIN - GAME SUMMARY REPORT\n";
    report << "======================================================\n";
    if (objectives[OBJ_MISSION_WON]) {
        report << "FINAL OUTCOME    : VICTORY\n";
    } else {
        report << "FINAL OUTCOME    : DEFEAT\n";
    }
    report << "FINAL SCORE      : " << score << " / " << MAX_SCORE << "\n";
    report << "REMAINING ENERGY : " << remaining_energy << " / " << MAX_ENERGY << "\n";
    report << "REMAINING TIME   : " << remaining_time << " / " << MAX_TIME << "\n";
    report << "------------------------------------------------------\n";
    report << "OBJECTIVES CHECKLIST:\n";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        report << (objectives[i] ? " [X] " : " [ ] ") << task_names[i] << "\n";
    }

    report << "------------------------------------------------------\n";
    report << "SESSION AUDIT LOG (" << action_count << " actions):\n";
    if (action_log == nullptr || action_count <= 0) {
        report << "  No actions recorded.\n";
    } else {
        for (int i = 0; i < action_count; i++) {
            report << "  " << (i + 1) << ". " << action_log[i] << "\n";
        }
    }
    report << "======================================================\n";
    report.close();
}