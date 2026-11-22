#include "physics.h"
#include "util.h"

// Movement validation and resource adjustments without structures
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime){
    energy = energy + deltaEnergy;
    time = time + deltaTime;
    energy = clampInt(energy, 0,MAX_ENERGY);
    time = clampInt(time, 0,MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore){
    score = score + deltaScore;
    score = clampInt(score,0,520); //520 are the maximumm scoring points
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol){
    for(int i=0;i<inventoryCount;i++){
        if(inventory[i]==itemSymbol) return 1;
    }
    return 0;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
    if (inventoryCount>=MAX_INVENTORY_CAPACITY) return 0;
    else{
        inventory[inventoryCount]=itemSymbol;
        inventoryCount++;
        return 1;
    }
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){
    for(int i = 0;i<inventoryCount;i++){
        if(inventory[i]==itemSymbol){
            inventoryCount--;
            for(;i<inventoryCount;i++){
                inventory[i]=inventory[i+1];
            }
            return 1;
        }
    }
    return 0;
}