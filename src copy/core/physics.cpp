#include "physics.h"
#include "util.h"

// Movement validation and resource adjustments without structures
void applyResourceDelta(int &energy, int &time, int deltaEnergy, int deltaTime)
{
    energy = energy + deltaEnergy;
    time = time + deltaTime;
    energy = clampInt(energy, 0, MAX_ENERGY);
    time = clampInt(time, 0, MAX_TIME);
}

void applyScoreDelta(int &score, int deltaScore)
{
    score = score + deltaScore;
    score = clampInt(score, 0, 520); // 520 are the maximumm scoring points
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
            return 1;
    }
    return 0;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, char itemSymbol)
{
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
        return 0;
    else
    {
        inventory[inventoryCount] = itemSymbol;
        inventoryCount++;
        return 1;
    }
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int &inventoryCount, char itemSymbol)
{
    for (int i = 0; i < inventoryCount; i++)
    {
        if (inventory[i] == itemSymbol)
        {
            inventoryCount--;
            for (; i < inventoryCount; i++)
            {
                inventory[i] = inventory[i + 1];
            }
            return 1;
        }
    }
    return 0;
}
//connection bw rooms
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType){
    outConnType = ' ';

    if(fromF<1 || fromF>NUM_FLOORS || toF<1 || toF>NUM_FLOORS) return 0;
    if(fromR<1 || fromR>ROOMS_PER_FLOOR || toR<1 || toR>ROOMS_PER_FLOOR) return 0;

    if(toF==fromF){
        // consecutives
        if(toR-fromR!=1 && fromR-toR!=1) return 0;

        int i;
        if(fromR<toR) i = fromR-1;
        else i = toR-1;

        char c = horizontalConn[fromF-1][i];
        if(c=='D' || c=='W' || c=='L'){
            outConnType = c;
            return 1;
        }
        else return 0; 
    }
    else{
        if(fromR==1 && toR==1){
            if((fromF==1 && toF==2) || (fromF==2 && toF==1) ||
               (fromF==2 && toF==3) || (fromF==3 && toF==2) ||
               (fromF==4 && toF==5) || (fromF==5 && toF==4)){
                outConnType = CONN_STAIRS;
                return 1;
            }
        }

        if((fromF==1 && toF==2) || (fromF==2 && toF==1)){
            if((fromR==2 || fromR==3) && (toR==2 || toR==3)){
                outConnType = CONN_LIFT1;
                return 1;
            }
        }

        if(fromR==4 && toR==4){
            if((fromF==2 || fromF==4 || fromF==5) && (toF==2 || toF==4 || toF==5)){
                outConnType = CONN_LIFT2;
                return 1;
            }
        }

        return 0;
    }
}
//this sees if the player can actually pass through that connection
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational){
                    (void)targetFloor;
                    (void)targetRoom;
                    if (connType=='D'||connType=='W'||connType=='S'||connType=='A'){
                        return 1;
                    }
                    if (connType == 'L'){
                        if (hasItem(inventory, inventoryCount, ENT_MASTER_KEY)){
                                return 1;
                        }
                    }
                    if (connType == 'B'){
                        if (lift2Operational==1){
                            return 1;
                        }
                        else{
                            for(int i = 0;i<inventoryCount;i++){
                                if (inventory[i]=='$'){
                                    if (emergencyTripsLeft>0) return 1;
                                }
                            }
                        }
                    }
                    return 0;
                 }