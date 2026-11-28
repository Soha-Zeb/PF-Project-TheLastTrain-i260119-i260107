#include "level.h"
#include "physics.h"
#include "util.h"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstring>
using namespace std;

// Modular implementation using primitive arrays for map parsing and verification

bool isRoomLabel(const char line[], int i,int len)
{
    if (i+4>=len)
    {
        return false;
    }
    if (line[i]!='F' || line[i+2]!='-'|| line[i+3]!='R')
    {
        return false;
    }
    if (line[i+1]<'1' || line[i+1]>'5')
    {
        return false;
    }
    if (line[i+4]<'1' || line[i+4]>'4')
    {
        return false;
    }
    return true;
}
bool isMapSymbol(char c)
{
    char symbols[] = "<)\\4*~;(!%$27^@&";
    for (int i=0; symbols[i]!='\0'; i++)
    {
        if (symbols[i] ==c)
        {
            return true;
        }
    }
    return false;
}

void putInRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
               int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR], int f, int r, char symbol)
{
    if (entityCounts[f][r]<MAX_ENTITIES_PER_ROOM)
    {
        roomEntities[f][r][entityCounts[f][r]]=symbol;
        entityCounts[f][r]++;
    }
}
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    for (int f=0; f<NUM_FLOORS; f++)
    {
        for (int r=0; r<ROOMS_PER_FLOOR; r++)
        {
            entityCounts[f][r]=0;
            for (int k=0; k<MAX_ENTITIES_PER_ROOM; k++)
            {
                roomEntities[f][r][k]=ENT_NONE;
            }
        }
        for (int r=0; r<ROOMS_PER_FLOOR-1; r++)
        {
            horizontalConn[f][r]=CONN_NONE;
        }
    }
    ifstream fin(filename);
    if (!fin.is_open())
    {
        return false;
    }

    char line[MAX_LINE_LEN];
    char itemLine[MAX_LINE_LEN];
    int roomsFound=0;

    while (fin.getline(line, MAX_LINE_LEN))
    {
        int len=strlen(line);
        int labelCol[ROOMS_PER_FLOOR];
        int labels=0;
        int floor=0;

        for (int i=0; i<len; i++)
        {
            if (labels<ROOMS_PER_FLOOR && isRoomLabel(line, i, len))
            {
                labelCol[labels]=i;
                floor=line[i+1]-'0';
                labels++;
            }
        }

        if (labels !=ROOMS_PER_FLOOR)
        {
            continue;
        }
        roomsFound =roomsFound+ROOMS_PER_FLOOR;

        // whatever is written between two room names is theconnection
        for (int k=0; k<ROOMS_PER_FLOOR-1; k++)
        {
            char found=CONN_NONE;
            int chars=0;
            for (int i =labelCol[k]+5; i<labelCol[k+1]; i++)
            {
                if (line[i]!=' ')
                {
                    found=line[i];
                    chars++;
                }
            }
            // "L1" is the lift shaft, not a door, so only single chars count
            if (chars==1)
            {
                if (found ==CONN_DOOR || found ==CONN_WINDOW || found ==CONN_LOCKED_DOOR || found ==CONN_SOLID_WALL)
                {
                    horizontalConn[floor-1][k]=found;
                }
            }
        }

        if (!fin.getline(itemLine, MAX_LINE_LEN))
        {
            break;
        }
        int itemLen=strlen(itemLine);

        for (int k=0; k<ROOMS_PER_FLOOR; k++)
        {
            int startCol=labelCol[k]-1;
            int endCol=labelCol[k]+10;
            for (int i=startCol; i<endCol && i<itemLen; i++)
            {
                if (i>=0 && isMapSymbol(itemLine[i]))
                {
                    putInRoom(roomEntities, entityCounts, floor-1, k, itemLine[i]);

                    if (itemLine[i]==ENT_ENERGY_PACK)
                    {
                        putInRoom(roomEntities, entityCounts, floor-1, k, itemLine[i]);
                    }
                }
            }
        }
    }

    fin.close();

    if (roomsFound!=TOTAL_ROOMS)
    {
        return false;
    }
    return true;
}

int textToNumber(const char* text)
{
    int num =0;
    for (int i =0; text[i] !='\0'; i++)
    {
        if (text[i]<'0' || text[i]>'9')
        {
            return -1;
        }
        num=num*10 + (text[i]-'0');
    }
    return num;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft)
{
    playerFloor = 0;
    playerRoom = 0;
    energy = INITIAL_ENERGY;
    time = INITIAL_TIME;
    score = INITIAL_SCORE;
    inventoryCount = 0;
    emergencyTripsLeft = 0;
    for (int i=0; i<MAX_INVENTORY_CAPACITY; i++)
    {
        inventory[i]=ENT_NONE;
    }
    for (int i=0; i<NUM_OBJECTIVES; i++)
    {
        objectives[i]=false;
    }

    ifstream fin(filename);
    if (!fin.is_open())
    {
        return false;
    }

    char key[64];
    char value[64];

    while (fin>>setw(64)>>key>>setw(64)>>value)
    {
        if (stringEquals(key, "INITIAL_ENERGY:"))
        {
            int n=textToNumber(value);
            if (n>=0)
            {
                energy=clampInt(n, 0,MAX_ENERGY);
            }
        }
        else if (stringEquals(key,"INITIAL_TIME:"))
        {
            int n=textToNumber(value);
            if (n>=0)
            {
                time=clampInt(n, 0,MAX_TIME);
            }
        }
        else if (stringEquals(key, "INITIAL_SCORE:"))
        {
            int n=textToNumber(value);
            if (n>=0)
            {
                score=n;
            }
        }
        else if (stringEquals(key, "START_ROOM:"))
        {
            if (strlen(value)==5 && value[0]=='F' && value[2]=='-' && value[3]=='R')
            {
                playerFloor=value[1]-'0';
                playerRoom=value[4]-'0';
            }
        }
        else if (stringEquals(key, "PASSENGER_RESCUED:"))
        {
            objectives[OBJ_PASSENGER_RESCUED]=stringEquals(value, "YES");
        }
        else if (stringEquals(key, "CAT_RESCUED:"))
        {
            objectives[OBJ_CAT_SECURED]=stringEquals(value, "YES");
        }
        else if (stringEquals(key, "CABINET_UNLOCKED:"))
        {
            objectives[OBJ_CABINET_UNLOCKED]=stringEquals(value, "YES");
        }
        else if (stringEquals(key, "TRAIN_KEY_COLLECTED:"))
        {
            objectives[OBJ_TRAIN_KEY] =stringEquals(value, "YES");
        }
        else if (stringEquals(key, "FUSE_INSTALLED:"))
        {
            objectives[OBJ_FUSE_INSTALLED] =stringEquals(value, "YES");
        }
        else if (stringEquals(key, "LIFT_PASS_COLLECTED:"))
        {
            objectives[OBJ_LIFT_PASS] =stringEquals(value, "YES");
        }
        else if (stringEquals(key, "TRAIN_PREPARED:"))
        {
            objectives[OBJ_TRAIN_PREPARED] =stringEquals(value, "YES");
        }
    }
    fin.close();
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1])
{
    if (startFloor<1 || startFloor>NUM_FLOORS || startRoom<1 || startRoom>ROOMS_PER_FLOOR)
    {
        cout<<"That room does not exist. Floor must be 1-5 and room 1-4." <<endl;
        return false;
    }

    bool reached[NUM_FLOORS][ROOMS_PER_FLOOR];
    for (int f=0; f<NUM_FLOORS; f++)
    {
        for (int r=0; r<ROOMS_PER_FLOOR; r++)
        {
            reached[f][r] =false;
        }
    }
    reached[startFloor-1][startRoom-1]=true;

    bool changed=true;
    while (changed)
    {
        changed=false;
        for (int f1=0; f1<NUM_FLOORS; f1++)
        {
            for (int r1=0; r1<ROOMS_PER_FLOOR; r1++)
            {
                if (!reached[f1][r1])
                {
                    continue;
                }
                for (int f2=0; f2<NUM_FLOORS; f2++)
                {
                    for (int r2=0; r2<ROOMS_PER_FLOOR; r2++)
                    {
                        char type;
                        if (!reached[f2][r2] && isDirectlyConnected(f1+1, r1+1, f2+1,r2+1, horizontalConn, type))
                        {
                            reached[f2][r2]=true;
                            changed=true;
                        }
                    }
                }
            }
        }
    }

    int total=0;
    for (int f=0; f<NUM_FLOORS; f++)
    {
        for (int r=0; r<ROOMS_PER_FLOOR; r++)
        {
            if (reached[f][r])
            {
                total++;
            }
        }
    }

    cout<<"Rooms reachable from F" <<startFloor<<"-R"<< startRoom<<": "<<total<<"/"<<TOTAL_ROOMS<<endl;

    if (total!=TOTAL_ROOMS)
    {
        cout<<"Some rooms cannot be reached from here. Pick another room."<<endl;
        return false;
    }
    return true;
}

const char* getEntityName(char entitySymbol)
{
    switch (entitySymbol)
    {
    case ENT_MASTER_KEY:
        return "Master Key";
    case ENT_ENERGY_PACK:
        return "Energy Pack";
    case ENT_EMERGENCY_TOOLKIT:
        return "Emergency Toolkit";
    case ENT_CLUE_4:
        return "Clue Digit 4";
    case ENT_FUSE:
        return "Fuse";
    case ENT_CAT:
        return "Cat";
    case ENT_CONTROL_PANEL:
        return "Control Panel";
    case ENT_LIFT_PASS:
        return "Lift Pass";
    case ENT_PASSENGER:
        return "Injured Passenger";
    case ENT_MEDICAL_KIT:
        return "Medical Kit";
    case ENT_EMERGENCY_CARD:
        return "Emergency Access Card";
    case ENT_CLUE_2:
        return "Clue Digit 2";
    case ENT_CLUE_7:
        return "Clue Digit 7";
    case ENT_CABINET_TRAIN_KEY:
        return "Cabinet / Train Key";
    case ENT_CAT_CARRIER:
        return "Cat Carrier";
    case ENT_OBSERVATION_TOKEN:
        return "Observation Token";
    default:
        return "Unknown";
    }
}

const char* getRoomName(int floor, int room)
{
    const char* names[NUM_FLOORS][ROOMS_PER_FLOOR] = {
        {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
        {"Lounge", "Archive", "Lab", "Meeting Room"},
        {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
        {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
        {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}};

    if (floor<1 || floor>NUM_FLOORS || room<1 || room>ROOMS_PER_FLOOR)
    {
        return "Unknown Room";
    }
    return names[floor-1][room-1];
}
