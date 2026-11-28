#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;

void runSimulation(int &, int &,
                   int &, int &, int &,
                   char[MAX_INVENTORY_CAPACITY], int &,
                   bool[NUM_OBJECTIVES], int &,
                   char[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int[NUM_FLOORS][ROOMS_PER_FLOOR])
{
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