#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <fstream>

using namespace std;

const int MAX_ACTIONS = 500;       // the most commands the log can hold
const int EMERGENCY_TRIPS_GRANTED = 3;

// reading one line till it ends
bool getInputLine(char line[MAX_LINE_LEN]){
    cin.getline(line, MAX_LINE_LEN);
    if(cin.fail() && cin.eof()){
        return 0;                       // ends
    }
    if(cin.fail()){                     // too long
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "That line is too long.\n";
        line[0] = '\0';
    }
    trimWhitespace(line);
    return 1;
}

// commands for playing
void printHelp(){
    cout << "Commands:\n";
    cout << "  move <floor> <room>   go to a connected room, e.g. move 3 1\n";
    cout << "  inspect               search the room for clues\n";
    cout << "  collect <symbol>      pick up an item, e.g. collect *\n";
    cout << "  use <symbol>          use an item, e.g. use %\n";
    cout << "  code <digits>         enter the cabinet code (in the Security Room)\n";
    cout << "  map                   show the building\n";
    cout << "  status                show the objectives checklist\n";
    cout << "  save / load           save or load your game\n";
    cout << "  help                  show this list\n";
    cout << "  quit                  leave the game\n";
}

// copies one entry into the log & does nothing if the log is full 
void addToLog(char log[][MAX_LINE_LEN], int& count, const char* text){
    if(count>=MAX_ACTIONS) return;
    int i = 0;
    while(text[i]!='\0' && i<MAX_LINE_LEN-1){
        log[count][i] = text[i];
        i++;
    }
    log[count][i] = '\0';
    count++;
}

// adds the session audit log at the bottom of the report file (append)
void appendAuditLog(const char* filename, const char log[][MAX_LINE_LEN], int count){
    ofstream file(filename, ios::app);          // ios::app = add at the end, do not overwrite
    if(!file){
        cout << "Could not write the audit log.\n";
        return;
    }
    file << "\nSESSION AUDIT LOG (" << count << " commands)\n";
    for(int i=0;i<count;i++){
        file << i+1 << ". " << log[i] << "\n";
    }
}

// copies the next word of the line into word, starting at position pos, and moves pos past it
void nextWord(const char line[], int& pos, char word[MAX_LINE_LEN]){
    while(line[pos]==' ' || line[pos]=='\t'){
        pos++;                                   // skip the spaces before the word
    }
    int n = 0;
    while(line[pos]!='\0' && line[pos]!=' ' && line[pos]!='\t'){
        word[n] = line[pos];
        n++;
        pos++;
    }
    word[n] = '\0';
}

// turns a word like "42" into a number; returns 0 if the word is not only digits
bool wordToInt(const char word[], int& value){
    if(word[0]=='\0') return 0;
    value = 0;
    for(int i=0; word[i]!='\0'; i++){
        if(word[i]<'0' || word[i]>'9') return 0;
        if(i>=6) return 0;                       // too many digits for a room or floor
        value = value*10 + (word[i]-'0');
    }
    return 1;
}

// adds a piece of text to the end of the entry
void appendText(char entry[MAX_LINE_LEN], int& len, const char* text){
    for(int i=0; text[i]!='\0' && len<MAX_LINE_LEN-1; i++){
        entry[len] = text[i];
        len++;
    }
    entry[len] = '\0';
}

// adds a number to the end of the entry, one digit at a time
void appendNumber(char entry[MAX_LINE_LEN], int& len, int value){
    if(value<0) value = 0;
    char digits[12];
    int count = 0;
    if(value==0){
        digits[0] = '0';
        count = 1;
    }
    while(value>0){
        digits[count] = '0' + value%10;          // the last digit of the number
        count++;
        value = value/10;
    }
    // the digits are in backwards order, so add them from the last one to the first
    for(int i=count-1; i>=0 && len<MAX_LINE_LEN-1; i--){
        entry[len] = digits[i];
        len++;
    }
    entry[len] = '\0';
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    char line[MAX_LINE_LEN];   // MAKES A STRING OF LETTERS TILL LIMIT
    bool started = 0;
    while(started==0){
        cout << "Enter your starting room (in this order :floor room), e.g. 4 2: ";
        if(getInputLine(line)==0){
            cout << "\nNo input. Exiting.\n";
            return;
        }
        int startFloor = 0;
        int startRoom = 0;
        int pos = 0;
        char word1[MAX_LINE_LEN];
        char word2[MAX_LINE_LEN];
        char extra[MAX_LINE_LEN];
        nextWord(line, pos, word1);
        nextWord(line, pos, word2);
        nextWord(line, pos, extra);
        if(extra[0]=='\0' && wordToInt(word1, startFloor)==1 && wordToInt(word2, startRoom)==1 &&
           validateStartingRoom(startFloor, startRoom, horizontalConn)==1){
            playerFloor = startFloor;
            playerRoom = startRoom;
            started = 1;
        }
        else{
            cout << "That is not a valid starting room. Try again.\n";
        }
    }    

    printHelp();
    char (*actionLog)[MAX_LINE_LEN] = new char[MAX_ACTIONS][MAX_LINE_LEN];
    int actionCount = 0;
    bool run = 1;   // game running
    bool over = 0;  // game over
    while(run==1){
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor-1][playerRoom-1]);
        cout << "\ntype here >";
        if(getInputLine(line)==0){
            cout << "\nInput has ended. Exiting...\n";
            break;
        }

        int pos = 0;                         // where we are in the line
        char cmd[MAX_LINE_LEN];
        nextWord(line, pos, cmd);
        if(cmd[0]=='\0') continue;           // empty line
        // make the command lowercase, so MOVE and Move also work
        for(int i=0; cmd[i]!='\0'; i++){
            if(cmd[i]>='A' && cmd[i]<='Z') cmd[i] = cmd[i] + ('a' - 'A');
        }

        if(stringEquals(cmd, "move")){
            int targetFloor = 0;
            int targetRoom = 0;
            char word1[MAX_LINE_LEN];
            char word2[MAX_LINE_LEN];
            char extra[MAX_LINE_LEN];
            nextWord(line, pos, word1);
            nextWord(line, pos, word2);
            nextWord(line, pos, extra);
            if(extra[0]!='\0' || wordToInt(word1, targetFloor)==0 || wordToInt(word2, targetRoom)==0){
                cout << "Follow Usage Command: move <floor> <room>\n";
            }
            else{
                handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                  energy, time, horizontalConn, inventory, inventoryCount,
                                  emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);
            }
        }
        else if(stringEquals(cmd, "inspect")){
            handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                 entityCounts[playerFloor-1][playerRoom-1], objectives, score);
        }
        else if(stringEquals(cmd, "collect")){
            char item[MAX_LINE_LEN];
            char extra[MAX_LINE_LEN];
            nextWord(line, pos, item);
            nextWord(line, pos, extra);
            if(item[0]=='\0' || item[1]!='\0' || extra[0]!='\0'){
                cout << "Follow Command Usage: collect <symbol>\n";
            }
            else{
                bool collected = handleCollectCommand(item[0], playerFloor, playerRoom, energy, time, score,
                                                      roomEntities, entityCounts[playerFloor-1][playerRoom-1],
                                                      inventory, inventoryCount, objectives);
                // the card gives emergency trips & the handler has no parameter for them
                if(collected==1 && item[0]==ENT_EMERGENCY_CARD){
                    emergencyTripsLeft = EMERGENCY_TRIPS_GRANTED;
                }
            }
        }
        else if(stringEquals(cmd, "use")){
            char item[MAX_LINE_LEN];
            char extra[MAX_LINE_LEN];
            nextWord(line, pos, item);
            nextWord(line, pos, extra);
            if(item[0]=='\0' || item[1]!='\0' || extra[0]!='\0'){
                cout << "Usage: use <symbol>\n";
            }
            else{
                handleUseCommand(item[0], playerFloor, playerRoom, energy, time, score,
                                 inventory, inventoryCount, objectives);
            }
        }
        else if(stringEquals(cmd, "code")){
            char code[MAX_LINE_LEN];
            char extra[MAX_LINE_LEN];
            nextWord(line, pos, code);
            nextWord(line, pos, extra);
            if(code[0]=='\0' || extra[0]!='\0'){
                cout << "Usage: code <digits>\n";
            }
            else{
                bool unlocked = handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score,
                                                           roomEntities, entityCounts[playerFloor-1][playerRoom-1]);
                // the handler has no energy or time parameters, so the cost is charged here
                if(unlocked==1){
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                    addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);   // the train key goes in the bag
                }
            }
        }
        else if(stringEquals(cmd, "map")){
            renderAsciiBuilding(playerFloor, playerRoom);
        }
        else if(stringEquals(cmd, "status")){
            renderObjectivesChecklist(objectives);
        }
        else if(stringEquals(cmd, "help")){
            printHelp();
        }
        else if(stringEquals(cmd, "save")){
            if(saveGameStateToFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score,
                                   inventory, inventoryCount, objectives, emergencyTripsLeft,
                                   roomEntities, entityCounts)==1){
                cout << "Game saved.\n";
            }
            else{
                cout << "Could not save the game.\n";
            }
        }
        else if(stringEquals(cmd, "load")){
            if(loadGameStateFromFile("out/savegame.txt", playerFloor, playerRoom, energy, time, score,
                                     inventory, inventoryCount, objectives, emergencyTripsLeft,
                                     roomEntities, entityCounts)==1){
                cout << "Game loaded.\n";
            }
            else{
                cout << "Could not load the game.\n";
            }
        }
        else if(stringEquals(cmd, "quit")){
            cout << "You left the game.\n";
            run = 0;
            continue;
        }
        else{
            cout << "Unknown command. Type help to see the commands.\n";
        }

        // record the command and the resources after it
        char entry[MAX_LINE_LEN];
        int len = 0;
        entry[0] = '\0';
        appendText(entry, len, line);
        appendText(entry, len, " -> E=");
        appendNumber(entry, len, energy);
        appendText(entry, len, " T=");
        appendNumber(entry, len, time);
        appendText(entry, len, " S=");
        appendNumber(entry, len, score);
        addToLog(actionLog, actionCount, entry);

        // now checking if game is over after any command
        if(checkEndConditions(energy, time, objectives)==1){
            if(objectives[OBJ_MISSION_WON]==0){
                objectives[OBJ_MISSION_FAILED] = 1;      // obviously then out of energy or time
            }
            over = 1;
            run = 0;
        }
    }

    // now game has ended or lost
    if(over==1){
        bool victory = (objectives[OBJ_MISSION_WON]==1);
        if(victory==1){
            cout << "\nVICTORY!!!! The train departs...BYE BYE\n";
        }
        else{
            cout << "\nMISSION FAILED: you ran out of energy or time... :( \nBetter Luck Next Time\n";
        }
        cout << "Final score: " << score << "\n";
        writeGameSummaryReport("out/game_summary.txt", score, energy, time, objectives, victory);
        appendAuditLog("out/game_summary.txt", actionLog, actionCount);
    }
    delete[] actionLog;
    actionLog = nullptr;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int &currentFloor, int &currentRoom,
                       int &energy, int &time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int &emergencyTripsLeft, bool lift2Operational)
{
    char connType;

    if (isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType) == 0)
    {
        cout << "Not Possible to Go There from Your Position\n";
        return 0;
    }
    if (canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)==0)
    {
        cout << "You Cant Reach There Yet\n";
        return 0;
    }

    //energy time changes
    int energySpend;
    int timeSpend;
    if (connType == 'W')
    {
        energySpend = COST_MOVE_WINDOW_ENERGY;
        timeSpend = COST_MOVE_WINDOW_TIME;
    }
    else if (connType == 'A' || connType == 'B')
    {
        energySpend = COST_MOVE_LIFT_ENERGY;
        timeSpend = COST_MOVE_LIFT_TIME;
    }
    else
    {
        energySpend = COST_MOVE_ORDINARY_ENERGY;
        timeSpend = COST_MOVE_ORDINARY_TIME;
    }

    if (connType == 'B' && lift2Operational == 0)
    {
        if (emergencyTripsLeft>0) emergencyTripsLeft--;
        else{
            cout << "No Emergency Trips Left.\nMake Lift 2 Operational .\n";
            return 0;
        }
    }
    currentFloor = targetFloor;
    currentRoom = targetRoom;
    applyResourceDelta(energy,time,energySpend,timeSpend);
    return 1;
}
//inspects only discovers & inspects(like clues of 4 2 7 etc)
bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score){
                            if (currentFloor>5||currentFloor<1||currentRoom>4||currentRoom<1){
                                cout << "Invalid Room\n";
                                return 0;
                            }
                            applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);  //first inspection costs energy n time
                            
                            if(objectives[OBJ_CLUE_4]==1 && objectives[OBJ_CLUE_2]==1 && objectives[OBJ_CLUE_7]==1){
                                cout << "You have already found all clues.\n";
                                return 1;
                            }
                            bool inspect = 0;
                            for(int i = 0; i< entityCount;i++){
                                char entity = roomEntities[currentFloor-1][currentRoom-1][i];
                                if(entity==ENT_CLUE_4 && objectives[OBJ_CLUE_4]==0){
                                    objectives[OBJ_CLUE_4]=1;
                                    applyScoreDelta(score, SCORE_CLUE_FOUND);
                                    cout << "You found a clue digit: 4\n";
                                    inspect = 1;
                                }
                                if(entity==ENT_CLUE_2 && objectives[OBJ_CLUE_2]==0){
                                    objectives[OBJ_CLUE_2]=1;
                                    applyScoreDelta(score, SCORE_CLUE_FOUND);
                                    cout << "You found a clue digit: 2\n";
                                    inspect = 1;
                                }
                                if(entity==ENT_CLUE_7 && objectives[OBJ_CLUE_7]==0){
                                    objectives[OBJ_CLUE_7]=1;
                                    applyScoreDelta(score, SCORE_CLUE_FOUND);
                                    cout << "You found a clue digit: 7\n";
                                    inspect = 1;
                                }
                            }
                            if (inspect==0){
                                cout << "You did not find any clues :( \n";
                            }
                            return 1;
                          }
//collects collectible items 
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]){
                            if (currentFloor>5||currentFloor<1||currentRoom>4||currentRoom<1){
                                cout << "Invalid Room\n";
                                return 0;
                            }
                            
                            int j = -1; //incase no item, otherwise will aslo help in using j for item position later
                            
                            for(int i = 0;i<entityCount;i++){
                                if (roomEntities[currentFloor-1][currentRoom-1][i]==itemSymbol){
                                    j = i;
                                    break;
                                }
                            }
                            if (j==-1){
                                cout<<"Item Not Found Here\n";
                                return 0;
                            }
                            //now the item can be collectable or instantly useable(energypack/toolkit/obs token)
                            int energyDiff = COST_ITEM_PICKUP_ENERGY;
                            int timeDiff = COST_ITEM_PICKUP_TIME;
                            if(itemSymbol==ENT_MASTER_KEY || itemSymbol==ENT_FUSE || itemSymbol==ENT_LIFT_PASS || itemSymbol==ENT_MEDICAL_KIT || itemSymbol==ENT_EMERGENCY_CARD || itemSymbol==ENT_CAT_CARRIER){
                                if(inventoryCount<MAX_INVENTORY_CAPACITY){
                                    
                                    addItem(inventory,inventoryCount,itemSymbol);
                                    cout << "You picked up the item.\n";

                                    if(itemSymbol==ENT_MASTER_KEY){
                                    objectives[OBJ_MASTER_KEY]=1;
                                    applyScoreDelta(score, SCORE_KEY_COLLECT);
                                    }
                                    if(itemSymbol==ENT_FUSE){
                                    objectives[OBJ_FUSE_COLLECTED]=1;
                                    }
                                    if(itemSymbol==ENT_LIFT_PASS){
                                    objectives[OBJ_LIFT_PASS]=1;
                                    applyScoreDelta(score, SCORE_LIFT_PASS);
                                        if(objectives[OBJ_FUSE_INSTALLED]==1){
                                            objectives[OBJ_LIFT2_ACTIVE]=1;
                                        }
                                    }
                                    if(itemSymbol==ENT_CAT_CARRIER){
                                        objectives[OBJ_CAT_CARRIER]=1;
                                    }
                                }
                                else{
                                    cout << "Your Bag is Full.\n";
                                    return 0;
                                }
                            }else if(itemSymbol==ENT_ENERGY_PACK || itemSymbol==ENT_EMERGENCY_TOOLKIT || itemSymbol==ENT_OBSERVATION_TOKEN){
                                
                                if(itemSymbol==ENT_ENERGY_PACK) energyDiff = energyDiff + BONUS_ENERGY_PACK;
                                if(itemSymbol==ENT_EMERGENCY_TOOLKIT) energyDiff = energyDiff + BONUS_EMERGENCY_TOOLKIT;
                                if(itemSymbol==ENT_OBSERVATION_TOKEN) timeDiff = timeDiff + BONUS_OBSERVATION_TOKEN;
                                cout << "Your Item Got Instantly Used.\n";
                            }else{
                                cout << "You Cannot Pick Up the Item.\n";
                                return 0;
                            }
                            // removing item from room
                            for(int i=j;i<entityCount-1;i++){
                                roomEntities[currentFloor-1][currentRoom-1][i] = roomEntities[currentFloor-1][currentRoom-1][i+1];
                            }
                            entityCount--;
                            applyResourceDelta(energy, time, energyDiff, timeDiff);
                            return 1;
                          }

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]){
                        if (currentFloor>5||currentFloor<1||currentRoom>4||currentRoom<1){
                            cout << "Invalid Room\n";
                            return 0;
                        }
                        //now only useable items are fuse , med kit , cat carrier and train key
                        if (itemSymbol==ENT_FUSE){
                            if(currentFloor!=3 || currentRoom!=4){
                                cout << "Fuse can not be Used Here.\n";
                                return 0;
                            }
                            if(hasItem(inventory, inventoryCount, ENT_FUSE)==0){
                                cout << "You do not have the fuse.\n";
                                return 0;
                            }
                            if(installFuseControlPanel(inventory, inventoryCount, objectives, score)==0){   //process of installing
                                cout << "Fuse is already installed.\n";
                                return 0;
                            }
                            cout << "Fuse Successfully Installed.\n";
                        }
                        else if(itemSymbol==ENT_CAT_CARRIER){
                            if(currentFloor!=3 || currentRoom!=3){
                                cout << "No cat here.\n";
                                return 0;
                            }
                            if(hasItem(inventory, inventoryCount, ENT_CAT_CARRIER)==0){
                                cout << "You do not have the cat carrier.\n";
                                return 0;
                            }
                            if(objectives[OBJ_CAT_SECURED]==1){
                                cout << "Cat is already secured.\n";
                                return 0;
                            }
                            applyScoreDelta(score, SCORE_SECURE_CAT);
                            objectives[OBJ_CAT_SECURED]=1;
                            
                            cout << "Cat Successfully Secured in the Carrier.\n";
                        }
                        else if(itemSymbol==ENT_MEDICAL_KIT){
                            if(currentFloor!=4 || currentRoom!=1){
                                cout << "Nobody to treat here.\n";
                                return 0;
                            }
                            if(hasItem(inventory, inventoryCount, ENT_MEDICAL_KIT)==0){
                                cout << "You do not have the medical kit.\n";
                                return 0;
                            }
                            if(objectives[OBJ_PASSENGER_RESCUED]==1){
                                cout << "Passenger is already rescued.\n";
                                return 0;
                            }
                            applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
                            objectives[OBJ_PASSENGER_RESCUED]=1;

                            cout << "Passenger Successfully Treated and Rescued.\n";
                        }
                        else if(itemSymbol==ENT_CABINET_TRAIN_KEY){
                            if(currentFloor!=5 || currentRoom!=2){
                                cout << "You need to be at Platform (floor 5, room 2) to board Train.\n";
                                return 0;
                            }
                            if(objectives[OBJ_TRAIN_KEY]==0){
                                cout << "You do not have the train key.\n";
                                return 0;
                            }
                            if(objectives[OBJ_TRAIN_PREPARED]==1){
                                cout << "Train is already prepared.\n";
                                return 0;
                            }
                            applyScoreDelta(score, SCORE_PREPARE_TRAIN);
                            objectives[OBJ_TRAIN_PREPARED]=1;
                            objectives[OBJ_MISSION_WON]=1;
                            //but if he rescued cat he would also get bonus for complete mission
                            if(objectives[OBJ_PASSENGER_RESCUED]==1 && objectives[OBJ_CAT_SECURED]==1){
                                applyScoreDelta(score, SCORE_MISSION_VICTORY);
                                cout << "Full mission victory bonus !!!!\n";
                            }
                            cout << "Train Prepared and Boarded.\nYou Are Good to Go.  :) \n";
                        }
                        else{
                            cout << "You Can't Use This Item.\n";
                            return 0;
                        }

                        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                        return 1;
                      }
                    
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount){
                                    if (currentFloor>5||currentFloor<1||currentRoom>4||currentRoom<1){
                                        cout << "Invalid Room\n";
                                        return 0;
                                    }
                                    // the cabinet is in the Security Room (floor 5, room 1)
                                    if(currentFloor!=5 || currentRoom!=1){
                                        cout << "The cabinet is in the Security Room (floor 5, room 1).\n";
                                        return 0;
                                    }
                                    if(objectives[OBJ_CABINET_UNLOCKED]==1){
                                        cout << "Cabinet is already unlocked.\n";
                                        return 0;
                                    }
                                    if(objectives[OBJ_CLUE_4]==0 || objectives[OBJ_CLUE_2]==0 || objectives[OBJ_CLUE_7]==0){
                                        cout << "Find All The Clues First.\n";
                                        return 0;
                                    }
                                    if(verifyCabinetCode(code, objectives)==0){
                                        cout << "INCORRECT CODE.\n";
                                        return 0;
                                    }     
                                    //removing item form the room
                                    int j = -1;
                                    for(int i=0;i<entityCount;i++){
                                        if(roomEntities[currentFloor-1][currentRoom-1][i]==ENT_CABINET_TRAIN_KEY){
                                                j = i;
                                                break;
                                        }
                                    }
                                    if(j!=-1){
                                        for(int i=j;i<entityCount-1;i++){
                                            roomEntities[currentFloor-1][currentRoom-1][i] = roomEntities[currentFloor-1][currentRoom-1][i+1];
                                        }
                                        entityCount--;
                                    }    
                                    objectives[OBJ_CABINET_UNLOCKED]=1;
                                    objectives[OBJ_TRAIN_KEY]=1;
                                    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
                                    applyScoreDelta(score, SCORE_TRAIN_KEY);
                                    cout << "The Cabinet is Open Now.\nCongrats! You Now Have 'The Train Key'.\n";
                                    cout << "To Complete the Game, Go to the Train Platform (floor 5, room 2) and type: use ^\n";
                                    return 1;  
                                }

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]){
    
    if(objectives[OBJ_MISSION_WON]==1) return 1;
    if(objectives[OBJ_MISSION_FAILED]==1) return 1;  //incase alr lost and the txt file doesnt work properly
    if(energy<=0 || time<=0) return 1;
    return 0;
}
