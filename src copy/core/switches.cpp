#include "switches.h"
#include "physics.h"
#include "util.h"

// Door lock mechanics, lifts, and cabinet verification without structures
bool canUseLift1(int fromFloor, int toFloor){
    if(  (fromFloor==1 && toFloor==2) ||  (fromFloor==2 && toFloor==1) ){
        return 1;
    }
    else return 0;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft){
    if((fromFloor==2||fromFloor==4||fromFloor==5)&&(fromFloor!=toFloor)&&(toFloor==2||toFloor==4||toFloor==5)){
        if (lift2Operational==1){
            return 1;
        }
        else{
            if(emergencyTripsLeft>0) return 1;
        }
    }
    return 0;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount){
    for (int i = 0;i<inventoryCount;i++){
        if(inventory[i]==ENT_MASTER_KEY) return 1;
    }
    return 0;
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score){
                                if(objectives[OBJ_FUSE_INSTALLED]==1) return 0;  //so u cant take 20 score again and again          
                            bool fuse=0;
                            int i;
                            for(i=0;i<inventoryCount;i++){
                                    if(inventory[i]==ENT_FUSE) {fuse=1; break;}
                            }
                            if(fuse == 1){
                                removeItem(inventory,inventoryCount,ENT_FUSE);
                                objectives[7]=1;  //OBJ_FUSE_INSTALLED=7
                                applyScoreDelta(score,SCORE_INSTALL_FUSE);
                                if(objectives[OBJ_LIFT_PASS]==1){
                                    objectives[OBJ_LIFT2_ACTIVE]=1;
                                }
                                return 1;
                            }
                            return 0;
                        }

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]){
    //first checcking if the player actually got the clues for the code 427
    if(objectives[OBJ_CLUE_4]==0 || objectives[OBJ_CLUE_2]==0 || objectives[OBJ_CLUE_7]==0){
        return 0;
    }
    if(enteredCode==nullptr) return 0;
    if(enteredCode[0]==ENT_CLUE_4 && enteredCode[1]==ENT_CLUE_2 && enteredCode[2]==ENT_CLUE_7 && enteredCode[3]=='\0'){
        return 1;
    }
    return 0;
}