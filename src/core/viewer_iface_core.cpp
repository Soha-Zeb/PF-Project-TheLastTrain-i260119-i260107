#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
using namespace std;

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, int emergencyTripsLeft)
{
    cout<<endl;
    cout<< "--------------------------------------------------"<<endl;
    cout<<" Location :F"<<playerFloor<<"-R"<<playerRoom<<" ("<< getRoomName(playerFloor, playerRoom)<<")"<<endl;
    cout<<" Energy   : "<<energy<<"/"<<MAX_ENERGY<< "   Time: "<<time<<"/"<<MAX_TIME<<"     Score: "<<score<<endl;
    cout<< " Inventory: ";
    if (inventoryCount ==0)
    {
        cout<<"empty";
    }
    for (int i=0; i<inventoryCount; i++)
    {
        if (inventory[i] ==ENT_CABINET_TRAIN_KEY)
        {
            cout<<"[^ Train Key] ";
        }
        else
        {
            cout<<"["<<inventory[i]<<" "<<getEntityName(inventory[i])<<"] ";
        }
    }
    cout<<endl;
    if (emergencyTripsLeft>0)
    {
        cout<<" Emergency lift trips left: "<<emergencyTripsLeft<<endl;
    }
    cout<<"--------------------------------------------------"<<endl;
}
void renderRoomDetails(int floor, int room,
     const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM], int entityCount)
{
    if (floor<1 || floor>NUM_FLOORS || room<1|| room>ROOMS_PER_FLOOR)
    {
        return;
    }
    cout<<"Room F"<<floor<<"-R"<<room<<" - "<<getRoomName(floor,room)<<endl;
    if (entityCount==0)
    {
        cout<<"  Nothing useful here."<<endl;
        return;
    }
    for (int i=0; i<entityCount && i<MAX_ENTITIES_PER_ROOM; i++)
    {
        char c =roomEntities[floor-1][room-1][i];
        cout<<"  "<<c<<"  "<<getEntityName(c)<<endl;
    }}
void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    char links[NUM_FLOORS][ROOMS_PER_FLOOR - 1] = {
        {'W', ' ', 'D'},
        {'D', ' ', 'D'},
        {'L', 'W', 'D'},
        {'W', '#', 'D'},
        {'D', 'D', 'W'}};

    cout<<endl;
    cout<<"        +-------+-------+-------+-------+"<<endl;
    for (int f=NUM_FLOORS; f>=1;f--)
    {
        cout<<" F"<<f<< "     |";
        for (int r=1; r<=ROOMS_PER_FLOOR; r++)
        {
            if (f==playerFloor && r==playerRoom)
            {
                cout << " *YOU* ";
            }
            else
            {
                cout<<" F"<<f<<"-R"<<r<<" ";
            }

            if (r<ROOMS_PER_FLOOR)
            {
                cout<<links[f-1][r-1];
            }
        }
        cout<<"|"<<endl;
        cout<< "        +-------+-------+-------+-------+"<<endl;
    }
    cout<<" D=door  W=window  L=locked door  #=wall"<<endl;
    cout<<" Stairs: F1-R1<->F2-R1, F2-R1<->F3-R1, F4-R1<->F5-R1" <<endl;
    cout<<" Lift 1: R2/R3 of floors 1 and 2" <<endl;
    cout<< " Lift 2: R4 of floors 2, 4 and 5" <<endl;
}

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    const char* names[] = {"Master Key collected", "Clue digit 4 found", "Clue digit 2 found",
                           "Clue digit 7 found", "Cabinet unlocked", "Train Key acquired",
                           "Fuse collected", "Fuse installed", "Lift Pass collected",
                           "Lift 2 working", "Passenger rescued", "Cat Carrier collected",
                           "Cat secured", "Train prepared", "Mission won"};

    printHeader("OBJECTIVES");
    for (int i=0; i<OBJ_MISSION_FAILED; i++)
    {
        if (objectives[i])
        {
            cout<< " [X] ";
        }
        else
        {
            cout<< " [ ] ";
        }
        cout<< names[i] << endl;
    }
}

