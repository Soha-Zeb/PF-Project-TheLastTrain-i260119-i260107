#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <iomanip>
using namespace std;

const char* SAVE_FILE = "./out/savegame.txt";
const char* SUMMARY_FILE = "./out/game_summary.txt";

void removeFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR], int f, int r, char sign){//removes entity from room
    int pos = -1;
    for (int i =0; i<entityCounts[f][r]; i++){//searches for symbol
        if (roomEntities[f][r][i] == sign){
            pos = i;
            break;}}
    if (pos == -1){
        return;}
    for (int i = pos; i <entityCounts[f][r]-1; i++){
        roomEntities[f][r][i] = roomEntities[f][r][i + 1]; }// shifting
    roomEntities[f][r][entityCounts[f][r] - 1] = ENT_NONE;
    entityCounts[f][r]--;
}

void showMenu(){//choices for player
    cout << " 1. Move to another room" << endl;
    cout << " 2. Inspect room" <<endl;
    cout << " 3. Collect item" << endl;
    cout << " 4. Use item" << endl;
    cout << " 5. Enter cabinet code" << endl;
    cout << " 6. Show building map" << endl;
    cout << " 7. Show objectives" << endl;
    cout << " 8. Save game" << endl;
    cout << " 9. Save and quit" << endl;
    cout << " 0. Quit without saving" << endl;
    cout << "Enter choice: ";
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){//main simulation of game
    if (objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS]){//conditions for lift 2 activity, pass & fuse
        objectives[OBJ_LIFT2_ACTIVE] = true;
    }

    bool playing = true;
    while (playing){
        renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
        showMenu();

        int choice = readNumber();
        if (choice == -1){
            cout << endl << "No more input. Game closed." << endl;
            break;}

        int f=playerFloor - 1;
        int r= playerRoom - 1;

        if (choice == 1){//moving
            cout << "Enter floor from 1 to 5: ";
            int toFloor = readNumber();
            cout << "Enter room from 1 to 4: ";
            int toRoom = readNumber();
            handleMoveCommand(toFloor, toRoom, playerFloor, playerRoom, energy, time,
                              horizontalConn, inventory, inventoryCount,
                              emergencyTripsLeft, objectives[OBJ_LIFT2_ACTIVE]);}
        else if(choice== 2){//inspection
            handleInspectCommand(playerFloor, playerRoom, energy, time,
                                 roomEntities, entityCounts[f][r], objectives, score);
        }
        else if (choice == 3){//item collection
            cout << "Enter item symbol to collect: ";
            char item = readSymbol();
            bool done = handleCollectCommand(item, playerFloor, playerRoom, energy, time, score,
                                             roomEntities, entityCounts[f][r],
                                             inventory, inventoryCount, objectives);
            if (done && item==ENT_EMERGENCY_CARD){
                emergencyTripsLeft = 3;
                cout << "You can now make 3 emergency trips on Lift 2." << endl;}
        }
        else if (choice == 4){//using item
            cout << "Enter item symbol to use: ";
            char item =readSymbol();
            bool done = handleUseCommand(item, playerFloor, playerRoom, energy, time, score,
                                         inventory, inventoryCount, objectives);
            if(done){
                if (objectives[OBJ_PASSENGER_RESCUED]){
                    removeFromRoom(roomEntities,entityCounts, 3, 0, ENT_PASSENGER);}
                if (objectives[OBJ_CAT_SECURED]){
                    removeFromRoom(roomEntities, entityCounts, 2, 2, ENT_CAT);}
            }}
        else if (choice == 5){//reading code
            char code[10];
            cout << "Enter 3 digit code: ";
            cin >> setw(10) >> code;
            if (cin.eof()){
                break;}
            trimWhitespace(code);
            bool done = handleUnlockCabinetCommand(code, playerFloor, playerRoom, objectives, score,
                                                   roomEntities, entityCounts[f][r]);
            if(done){
                applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);}
        }
        else if (choice == 6){//map
            renderAsciiBuilding(playerFloor, playerRoom);}
        else if (choice == 7){//objectives
            renderObjectivesChecklist(objectives);}
        else if (choice == 8 ||choice == 9){//saving game
            bool saved = saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                             inventory, inventoryCount, objectives, emergencyTripsLeft,
                                             roomEntities, entityCounts);
            if(saved){
                cout << "Game saved to" << SAVE_FILE << endl;
            }
            if (choice== 9){
                cout << "Goodbye!! Load your game next time to continue." << endl;
                playing = false;}
        }
        else if (choice == 0){
            cout << "Quitting without saving." << endl;
            playing = false;}
        else{//validation
            cout << "Invalid choice. Pick a number from the menu." << endl;
        }

        if (playing &&checkEndConditions(energy, time, objectives)){
            bool won = objectives[OBJ_MISSION_WON];
            if (!won){
                objectives[OBJ_MISSION_FAILED] = true;}

            printHeader("GAME OVER");
            if(won){
                cout << "You boarded the last train with the passenger and the cat. VICTORY!" << endl;}
            else if (energy <= 0){
                cout << "You ran out of energy. Mission failed." << endl;
            }
            else{
                cout << "You ran out of time. Mission failed." << endl;
            }
            cout << "Final score: " << score << "/ 520" << endl;

            writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, won);
            saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score,
                                inventory, inventoryCount, objectives, emergencyTripsLeft,
                                roomEntities, entityCounts);
            cout << "Summary written to" << SUMMARY_FILE << endl;
            playing = false;
        }
    }
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational){//movement check
    if (targetFloor< 1 || targetFloor>NUM_FLOORS || targetRoom<1 || targetRoom>ROOMS_PER_FLOOR){//validation
        cout << "That room does not exist." << endl;
        return false;}
    if (targetFloor==currentFloor && targetRoom== currentRoom){//no movement
        cout << "You are already in this room." << endl;
        return false;}

    char type;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, type)){//checks type of conection
        if (type == CONN_SOLID_WALL){
            cout << "There is a solid wall in the way :)" << endl;}
        else{
            cout << "No direct way from here to Floor" << targetFloor <<"-Room"<<targetRoom <<"><." << endl;}
        return false;}

    if (type == CONN_LIFT1&& !canUseLift1(currentFloor, targetFloor)){//checking for lifts
        cout<<"Lift 1 only goes between floor 1 and floor 2." << endl;
        return false;}
    if (type == CONN_LIFT2 &&!canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)){
        cout << "Lift 2 is not working.Install the fuse and get the Lift Pass first."<< endl;
        return false;
    }

    if (!canTraverse(targetFloor, targetRoom, type, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)){
        if (type==CONN_LOCKED_DOOR){
            cout << "The door is locked. You need the Master Key!" << endl;}
        else{
            cout << "You can't go that way right now :)" << endl;}
        return false;}

    //callculating costs for movement
    if (type == CONN_WINDOW){//window
        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
        cout << "You climbed through the window :D" << endl;}
    else if (type == CONN_LIFT1|| type==CONN_LIFT2){
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
        cout << "You took the lift :D" << endl;
        if (type == CONN_LIFT2 && !lift2Operational){
            emergencyTripsLeft--;
            cout << "Emergency trip used. Trips left: "<< emergencyTripsLeft << endl;
        }
    }
    else if (type == CONN_STAIRS){//staircase
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
        cout << "You took the stairs :D" << endl;}
    else{
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
        if (type == CONN_LOCKED_DOOR)
        {
            cout << "You unlocked the door with the Master Key and went through :D" << endl;}
        else{
            cout << "You went through the door :D" << endl;
        }
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "You are now in Floor" << currentFloor << "-Room" << currentRoom << " (" << getRoomName(currentFloor, currentRoom) << ")." << endl;
    return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score){//inspection checking

    if (currentFloor <1 || currentFloor> NUM_FLOORS || currentRoom< 1|| currentRoom>ROOMS_PER_FLOOR){
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    cout << "You search the room ##..." << endl;
    renderRoomDetails(currentFloor, currentRoom, roomEntities, entityCount);

    for (int i = 0; i < entityCount; i++)//clue digits
    {
        char c = roomEntities[currentFloor - 1][currentRoom - 1][i];
        int index = -1;
        if (c == ENT_CLUE_4){
            index = OBJ_CLUE_4;}
        else if (c == ENT_CLUE_2){
            index = OBJ_CLUE_2;
        }
        else if (c == ENT_CLUE_7){
            index = OBJ_CLUE_7;
        }

        if (index != -1&&!objectives[index]){
            objectives[index] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found clue digit " << c << "❗❗ (+" << SCORE_CLUE_FOUND << " points)" << endl;}
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]){//collection checking
    int f = currentFloor-1;
    int r = currentRoom- 1;

    int pos = -1;
    for (int i = 0; i<entityCount; i++){//searching
        if (roomEntities[f][r][i]==itemSymbol){
            pos = i;
            break;}
    }
    if (pos == -1){
        cout << "That item is not in this room :)" << endl;
        return false;}

    if(itemSymbol==ENT_CLUE_4 ||itemSymbol==ENT_CLUE_2 ||itemSymbol==ENT_CLUE_7){
        cout << "Clue digits can't be picked up. Inspect the room to note them xD"<< endl;
        return false;}
    if (itemSymbol == ENT_PASSENGER || itemSymbol == ENT_CAT){
        cout << "You need the right item first. Try using it here" << endl;
        return false;
    }
    if (itemSymbol == ENT_CONTROL_PANEL){
        cout <<"The control panel is fixed to the wall."<< endl;
        return false;}
    if (itemSymbol == ENT_CABINET_TRAIN_KEY){
        cout << "The cabinet is locked.Enter the code to open it." << endl;
        return false;}

    // these three are used straight away, they don't go in the bag
    bool instant =(itemSymbol ==ENT_ENERGY_PACK || itemSymbol==ENT_EMERGENCY_TOOLKIT || itemSymbol==ENT_OBSERVATION_TOKEN);
    if (!instant&& inventoryCount >= MAX_INVENTORY_CAPACITY){
        cout << "Your inventory is full."<<endl;
        return false;}

    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    // take it out of the room
    for (int i = pos;i < entityCount - 1; i++){
        roomEntities[f][r][i] = roomEntities[f][r][i + 1];}
    roomEntities[f][r][entityCount - 1] =ENT_NONE;
    entityCount--;

    if (itemSymbol == ENT_ENERGY_PACK){
        applyResourceDelta(energy, time,BONUS_ENERGY_PACK, 0);
        cout << "Energy Pack used. +"<< BONUS_ENERGY_PACK << " energy." << endl;}
    else if (itemSymbol== ENT_EMERGENCY_TOOLKIT){
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Emergency Toolkit used. +" << BONUS_EMERGENCY_TOOLKIT << " energy." << endl;
    }
    else if (itemSymbol== ENT_OBSERVATION_TOKEN){
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "Observation Token used. +" << BONUS_OBSERVATION_TOKEN << " time." << endl;
    }
    else{
        addItem(inventory, inventoryCount, itemSymbol);
        cout<< getEntityName(itemSymbol) << " added to inventory." << endl;
        if (itemSymbol == ENT_MASTER_KEY){
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
            cout << "+" << SCORE_KEY_COLLECT << " points" << endl;}
        else if (itemSymbol == ENT_FUSE){
            objectives[OBJ_FUSE_COLLECTED] = true;}
        else if (itemSymbol==ENT_LIFT_PASS){
            objectives[OBJ_LIFT_PASS]= true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
            cout << "+" << SCORE_LIFT_PASS << "points" << endl;
            if (objectives[OBJ_FUSE_INSTALLED])
            {
                objectives[OBJ_LIFT2_ACTIVE] = true;
                cout << "Lift 2 is now working normally." << endl;
            }
        }
        else if (itemSymbol == ENT_CAT_CARRIER){
            objectives[OBJ_CAT_CARRIER] = true;
        }}
    return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "You don't have that item." << endl;
        return false;
    }

    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1 || objectives[OBJ_PASSENGER_RESCUED])
        {
            cout << "There is no one to treat here." << endl;
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        cout << "You treated the injured passenger. Passenger rescued! (+" << SCORE_RESCUE_PASSENGER << " points)" << endl;
        return true;
    }

    if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3 || objectives[OBJ_CAT_SECURED])
        {
            cout << "There is no cat here." << endl;
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        cout << "The cat is safe in the carrier. Cat secured! (+" << SCORE_SECURE_CAT << " points)" << endl;
        return true;
    }

    if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            cout << "The control panel is in F3-R4." << endl;
            return false;
        }
        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))
        {
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (currentFloor != 5 || currentRoom != 2)
        {
            cout << "The train is at the Boarding Platform (F5-R2)." << endl;
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED])
        {
            cout << "You can't leave yet. Rescue the passenger and secure the cat first." << endl;
            return false;
        }
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        cout << "Train started with the Train Key. Everyone is on board! (+" << SCORE_PREPARE_TRAIN << " points)" << endl;
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        cout << "Mission complete bonus! (+" << SCORE_MISSION_VICTORY << " points)" << endl;
        return true;
    }

    if (itemSymbol == ENT_MASTER_KEY)
    {
        cout << "The Master Key opens the locked door between F3-R1 and F3-R2 when you walk through." << endl;
    }
    else if (itemSymbol == ENT_LIFT_PASS || itemSymbol == ENT_EMERGENCY_CARD)
    {
        cout << "This is used automatically when you take Lift 2." << endl;
    }
    else
    {
        cout << "You can't use that here." << endl;
    }
    return false;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    if (currentFloor != 5 || currentRoom != 1)
    {
        cout << "The cabinet is in the Security Room (F5-R1)." << endl;
        return false;
    }
    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is already open." << endl;
        return false;
    }
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
    {
        cout << "You don't know the full code yet. Find all three clue digits." << endl;
        return false;
    }
    if (!verifyCabinetCode(code, objectives))
    {
        cout << "Wrong code. The cabinet stays locked." << endl;
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    cout << "Cabinet unlocked! (+" << SCORE_CABINET_UNLOCK << " points)" << endl;

    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    cout << "You took the Train Key. (+" << SCORE_TRAIN_KEY << " points)" << endl;

    // cabinet is empty now
    int pos = -1;
    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[4][0][i] == ENT_CABINET_TRAIN_KEY)
        {
            pos = i;
        }
    }
    if (pos != -1)
    {
        for (int i = pos; i < entityCount - 1; i++)
        {
            roomEntities[4][0][i] = roomEntities[4][0][i + 1];
        }
        roomEntities[4][0][entityCount - 1] = ENT_NONE;
        entityCount--;
    }
    return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_MISSION_WON])
    {
        return true;
    }
    if (energy <= 0 || time <= 0)
    {
        return true;
    }
    return false;
}
