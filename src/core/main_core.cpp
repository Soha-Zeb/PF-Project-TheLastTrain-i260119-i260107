#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <iostream>
using namespace std;

int main()
{
    int playerFloor=1;
    int playerRoom=1;
    int energy=INITIAL_ENERGY;
    int time=INITIAL_TIME;
    int score=INITIAL_SCORE;

    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount=0;
    int emergencyTripsLeft=0;

    bool objectives[NUM_OBJECTIVES]={false};

    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]={{0}};

    const char* mapFile="./data/building.txt";
    const char* initStateFile="./data/initial-state.txt";
    const char* saveFile="./out/savegame.txt";

    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts))
    {
        cout<<"Error: Could not load "<<mapFile<<endl;
        cout<<"Run the game from the project folder."<<endl;
        return 1; }

    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft))
    {
        cout<<"Error: Could not load "<<initStateFile<<endl;
        return 1;}

    printHeader("THE LAST TRAIN");
    cout<<" Rescue the passenger and the cat, find the Train Keyand reach the train before energy or time runs out."<<endl;
    cout<<" 1. New game"<<endl;
    cout<<" 2. Load saved game"<<endl;
    cout<<"Enter choice: ";

    int choice=readNumber();
    while(choice!=1 && choice!=2){
    if (choice==-1)
    {
        return 0; }
    cout<<"Invalid Choice. Enter 1 for a new game or 2 to load:";
    choice=readNumber();}
    bool loaded = false;
    if (choice==2)
    {
        loaded = loadGameStateFromFile(saveFile, playerFloor, playerRoom, energy, time, score,
          inventory, inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts);

        if (loaded &&checkEndConditions(energy, time, objectives))
        {
            cout<<"That saved game is already finished."<<endl;
            loaded=false; }
        if (loaded)
        {
            cout<<"Saved game loaded."<<endl;  }
        else
        {
        cout<<"No valid saved game found. Starting a new game."<<endl;
         // load again because the failed load may have changedd some values
         loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts);
         loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives, emergencyTripsLeft);
        }
    }

    if (!loaded)
    {
        bool valid=false;
        if (playerFloor!=0)
        {
        valid=validateStartingRoom(playerFloor, playerRoom, horizontalConn); }

        while (!valid)
        {
            renderAsciiBuilding(0, 0);
            cout<<"Choose your starting room."<<endl;
            cout<<"Floor (1-5): ";
            playerFloor=readNumber();
            cout<< "Room (1-4): ";
            playerRoom=readNumber();
            if (playerFloor==-1 || playerRoom==-1)
            {
                return 0; }
            valid=validateStartingRoom(playerFloor, playerRoom, horizontalConn);
        }
    }
    runSimulation(playerFloor, playerRoom, energy, time, score,inventory, inventoryCount, objectives, emergencyTripsLeft,horizontalConn, roomEntities, entityCounts);
    return 0;
}
