#include "physics.h"
#include "switches.h"
#include "util.h"

// Movement validation and resource adjustments without structures

bool isDirectlyConnected(int fromF, int fromR, int toF, int toR, const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType)
{
    outConnType = CONN_NONE;

    if (fromF < 1||fromF>NUM_FLOORS || toF < 1 ||toF >NUM_FLOORS){ //room and floor validation
        return false;
    }
    if (fromR < 1 || fromR > ROOMS_PER_FLOOR || toR < 1 || toR > ROOMS_PER_FLOOR){
        return false;}

    if (fromF==toF){//if same floor
        if (toR==fromR+1){//dest room to right
            outConnType = horizontalConn[fromF - 1][fromR - 1];}
        else if (toR == fromR - 1){//dest room to left
            outConnType = horizontalConn[fromF - 1][toR - 1];
        }

        if (outConnType == CONN_DOOR||outConnType == CONN_WINDOW||outConnType==CONN_LOCKED_DOOR){
            return true;}
        return false;
    }

    if (fromR==1 && toR== 1){//accounts for all staircases between floors 
        if ((fromF==1 && toF==2) ||(fromF ==2 && toF == 1)){
            outConnType = CONN_STAIRS;
            return true;}
        if ((fromF ==2&& toF== 3) ||(fromF ==3 && toF ==2)){
            outConnType= CONN_STAIRS;
            return true;}
        if ((fromF== 4&& toF== 5) ||(fromF==5 && toF== 4)){
            outConnType = CONN_STAIRS;
            return true;}
    }

    if ((fromR == 2||fromR ==3)&& (toR== 2|| toR == 3)){//lift 1 from rooms 2 and 3 of floors 1 and 2
        if ((fromF== 1 &&toF ==2)||(fromF == 2 &&toF== 1)){
            outConnType= CONN_LIFT1;
            return true;}
    }

    if (fromR ==4&&toR==4){//lift 2
        bool fromOk=(fromF == 2||fromF == 4||fromF == 5);
        bool toOk=(toF == 2||toF ==4 ||toF == 5);
        if (fromOk&& toOk){
            outConnType = CONN_LIFT2;
            return true;}
    }return false;
}

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational)
{
    if (targetFloor<1 || targetFloor>NUM_FLOORS||targetRoom<1 || targetRoom>ROOMS_PER_FLOOR){
        return false;}
    if (connType==CONN_NONE || connType==CONN_SOLID_WALL){
        return false;}

    if (connType==CONN_LOCKED_DOOR){//only locked door on floor 3 b/w room 1 and 2
        return unlockFloor3Door(inventory, inventoryCount);}

    if (connType==CONN_LIFT2){//lift check
        if (lift2Operational){
            return true;}
        if (hasItem(inventory,inventoryCount, ENT_EMERGENCY_CARD)&&emergencyTripsLeft > 0){
            return true;}
        return false;
    }

    return true;
}

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime){
    energy = clampInt(energy+deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time+ deltaTime, 0, MAX_TIME);
}

void applyScoreDelta(int& score, int deltaScore){
    score = score + deltaScore;
    if (score < 0){
        score = 0;
    }
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol){//searches inventory
    for (int i = 0;i <inventoryCount && i<MAX_INVENTORY_CAPACITY; i++){
        if (inventory[i]== itemSymbol){
            return true;}
    }
    return false;
}

bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol)
{//adds itme to next free position
    if (inventoryCount < 0 ||inventoryCount >= MAX_INVENTORY_CAPACITY){
        return false;
    }
    inventory[inventoryCount]=itemSymbol;
    inventoryCount++;
    return true;
}

bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol){//removes item and closes empty gap
    if (inventoryCount <= 0 || inventoryCount > MAX_INVENTORY_CAPACITY){
    return false;}
    int pos = -1;
    for (int i = 0; i < inventoryCount; i++){
        if (inventory[i] == itemSymbol){
            pos = i;
            break;}
    }
    if (pos == -1){
        return false;}
    for (int i = pos; i < inventoryCount - 1; i++){
        inventory[i] = inventory[i + 1];}
    inventory[inventoryCount - 1] = ENT_NONE;
    inventoryCount--;
    return true;
}
