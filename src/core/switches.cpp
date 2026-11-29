#include "switches.h"
#include "physics.h"
#include "util.h"
#include <iostream>
using namespace std;

bool canUseLift1(int fromFloor, int toFloor)
{
    if (fromFloor==toFloor)
    {
        return false;
    }
    if ((fromFloor==1 || fromFloor==2) && (toFloor==1 || toFloor==2))
    {
        return true;
    }
    return false;
}

bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft)
{
    if (fromFloor==toFloor)
    {
        return false;
    }
    if (fromFloor==1 || fromFloor==3 || toFloor==1 || toFloor==3)
    {
        return false;
    }
    if (lift2Operational)
    {
        return true;
    }
    if (emergencyTripsLeft >0)
    {
        return true;
    }
    return false;
}

bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount)
{
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,  bool objectives[NUM_OBJECTIVES], int& score)
{
    if (objectives[OBJ_FUSE_INSTALLED])
    {
        cout << "The fuse is already installed." <<endl;
        return false;
    }
    if (!removeItem(inventory, inventoryCount, ENT_FUSE))
    {
        cout << "You don't have the fuse." <<endl;
        return false;
    }

    objectives[OBJ_FUSE_INSTALLED] =true;
    applyScoreDelta(score, SCORE_INSTALL_FUSE);
    cout << "Fuse installed in the control panel. (+" << SCORE_INSTALL_FUSE << " points)" <<endl;

    if (objectives[OBJ_LIFT_PASS])
    {
        objectives[OBJ_LIFT2_ACTIVE] = true;
        cout << "Lift 2 is now working normally." <<endl;
    }
    else
    {
        cout << "Lift 2 has power now, but you still need the Lift Pass." <<endl;
    }
    return true;
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES])
{
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7])
    {
        return false;
    }
    return stringEquals(enteredCode, "427");
}

