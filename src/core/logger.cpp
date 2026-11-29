#include "logger.h"
#include <fstream>
#include <iostream>
#include <cstring>

const int MAX_SCORE = 520;

bool isValidSavedSymbol(char ch) {
    const char symbols[] = "<)\\4*~;(!%$27^@&";
    for (int i = 0; symbols[i] != '\0'; i++) {
        if (ch == symbols[i]) {
            return true;
        }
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

// Converts a digits-only string ('0'..'9') into an integer
bool parseNumber(const char* text, int& out_num) {
    if (text == nullptr || text[0] == '\0') {
        return false;
    }
    int num = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        if (text[i] < '0' || text[i] > '9' || num > 100000) {
            return false;
        }
        num = num * 10 + (text[i] - '0');
    }
    out_num = num;
    return true;
}

// Reads one "KEY: VALUE" line and splits it at ": "
bool readKeyAndValue(std::ifstream& file, char key[MAX_LINE_LEN], char val[MAX_LINE_LEN]) {
    char line[MAX_LINE_LEN];
    if (!readCleanLine(file, line)) {
        return false;
    }
    int colon = -1;
    for (int i = 0; line[i] != '\0'; i++) {
        if (line[i] == ':') {
            colon = i;
            break;
        }
    }
    if (colon <= 0 || line[colon + 1] != ' ') {
        return false;
    }
    for (int i = 0; i < colon; i++) {
        key[i] = line[i];
    }
    key[colon] = '\0';

    int v = 0;
    for (int i = colon + 2; line[i] != '\0'; i++) {
        val[v++] = line[i];
    }
    val[v] = '\0';
    return v > 0;
}

// Save current game snapshot to out/savegame.txt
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

// Load and strictly validate savegame.txt before applying state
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
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                tmp_entities[f][r][e] = ENT_NONE;
        }
    }

    char key[MAX_LINE_LEN];
    char val[MAX_LINE_LEN];

    const char* labels[7] = {
        "PLAYER_FLOOR", "PLAYER_ROOM", "ENERGY", "TIME",
        "SCORE", "EMERGENCY_TRIPS", "INVENTORY_COUNT"
    };
    int* targets[7] = {
        &tmp_floor, &tmp_room, &tmp_energy, &tmp_time,
        &tmp_score, &tmp_trips, &tmp_inv_count
    };

    for (int k = 0; k < 7; k++) {
        if (!readKeyAndValue(in_file, key, val))
            return false;
        if (std::strcmp(key, labels[k]) != 0)
            return false;
        if (!parseNumber(val, *targets[k]))
            return false;
    }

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

    if (!readKeyAndValue(in_file, key, val) || std::strcmp(key, "INVENTORY") != 0)
        return false;
    if (tmp_inv_count == 0) {
        if (std::strcmp(val, "NONE") != 0)
            return false;
    } else {
        if (int(std::strlen(val)) != tmp_inv_count)
            return false;
        for (int i = 0; i < tmp_inv_count; i++) {
            if (!isValidSavedSymbol(val[i]))
                return false;
            tmp_inv[i] = val[i];
        }
    }

    if (!readKeyAndValue(in_file, key, val) || std::strcmp(key, "OBJECTIVES") != 0)
        return false;
    if (int(std::strlen(val)) != NUM_OBJECTIVES)
        return false;
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        if (val[i] == '1')
            tmp_obj[i] = true;
        else if (val[i] == '0')
            tmp_obj[i] = false;
        else
            return false;
    }

    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            if (!readKeyAndValue(in_file, key, val))
                return false;

            char expected_key[16] = {
                'R', 'O', 'O', 'M', '_', 'F', char('0' + f),
                '_', 'R', char('0' + r), '\0'
            };
            if (std::strcmp(key, expected_key) != 0)
                return false;

            int space = -1;
            for (int i = 0; val[i] != '\0'; i++) {
                if (val[i] == ' ') {
                    space = i;
                    break;
                }
            }
            if (space <= 0 || space >= 15)
                return false;

            char count_str[16];
            for (int i = 0; i < space; i++) {
                count_str[i] = val[i];
            }
            count_str[space] = '\0';

            int count = 0;
            if (!parseNumber(count_str, count))
                return false;
            if (count < 0 || count > MAX_ENTITIES_PER_ROOM)
                return false;

            const char* items = val + space + 1;
            if (items[0] == '\0')
                return false;

            if (count == 0) {
                if (std::strcmp(items, "NONE") != 0)
                    return false;
            } else {
                if (int(std::strlen(items)) != count)
                    return false;
                for (int e = 0; e < count; e++) {
                    if (!isValidSavedSymbol(items[e]))
                        return false;
                    tmp_entities[f - 1][r - 1][e] = items[e];
                }
            }
            tmp_counts[f - 1][r - 1] = count;
        }
    }

    char extra_line[MAX_LINE_LEN];
    if (readCleanLine(in_file, extra_line))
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

// Write final victory/defeat report
void writeGameSummaryReport(const char* filename,
                            int score, int remaining_energy, int remaining_time,
                            const bool objectives[NUM_OBJECTIVES], bool victory) {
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

    report << "######################################################\n";
    report << "           THE LAST TRAIN - GAME SUMMARY REPORT\n";
    report << "######################################################\n";
    if (victory || objectives[OBJ_MISSION_WON]) {
        report << "FINAL OUTCOME    : VICTORY\n";
    } else {
        report << "FINAL OUTCOME    : DEFEAT\n";
    }
    report << "FINAL SCORE : " << score << " / " << MAX_SCORE << "\n";
    report << "REMAINING ENERGY : " << remaining_energy << " / " << MAX_ENERGY << "\n";
    report << "REMAINING TIME : " << remaining_time << " / " << MAX_TIME << "\n";
    report << "------------------------------------------------------\n";
    report << "OBJECTIVES CHECKLIST:\n";
    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        report << (objectives[i] ? " (X) " : " ( ) ") << task_names[i] << "\n";
    }
    report << "======================================================\n";
    report.close();
}