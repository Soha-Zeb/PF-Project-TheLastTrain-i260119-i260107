#include "logger.h"
#include "util.h"
#include <iostream>
#include <fstream>
#include <iomanip>
using namespace std;

// File persistence for savegame.txt and game_summary.txt using primitive variables

bool saveGameStateToFile(const char* filename, int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ofstream fout(filename);
    if (!fout.is_open()){
        cout << "Error: could not open " << filename << " for saving." << endl;
        return false;}

    fout << "PLAYER_FLOOR " << playerFloor << endl;
    fout << "PLAYER_ROOM "<<playerRoom << endl;
    fout << "ENERGY " << energy << endl;
    fout << "TIME " << time << endl;
    fout << "SCORE " << score << endl;
    fout << "EMERGENCY_TRIPS " <<emergencyTripsLeft <<endl;

    fout << "INVENTORY_COUNT " <<inventoryCount<< endl;
    fout << "INVENTORY";
    for (int i = 0; i<inventoryCount;i++){
        fout << " " << inventory[i];}
    fout << endl;

    fout << "OBJECTIVES";
    for (int i =0;i<NUM_OBJECTIVES;i++){
        if (objectives[i]){
            fout << " 1";}
        else{
            fout << " 0";}}
    fout << endl;

    // what is still left in each room
    for (int f = 0; f < NUM_FLOORS; f++){
        for (int r = 0; r < ROOMS_PER_FLOOR; r++){
            fout << "ROOM " <<f + 1 <<" "<< r + 1<<" " << entityCounts[f][r];
            for (int k=0; k<entityCounts[f][r]; k++){
                fout << " " << roomEntities[f][r][k];}
            fout << endl;}
    }

    fout.close();
    return true;
}

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    ifstream fin(filename);
    if (!fin.is_open()){
        return false;}
    char label[32];//reads every variable separately using StringEquals from utility
    fin >> setw(32) >> label >> playerFloor;
    if (!stringEquals(label, "PLAYER_FLOOR")){
        return false;
    }
    fin >> setw(32) >> label >> playerRoom;
    if (!stringEquals(label, "PLAYER_ROOM")){
        return false;
    }
    fin >> setw(32) >> label >> energy;
    if (!stringEquals(label, "ENERGY")){
        return false;
    }
    fin >> setw(32) >> label >> time;
    if (!stringEquals(label, "TIME")){
        return false;
    }
    fin >> setw(32) >> label >> score;
    if (!stringEquals(label, "SCORE")){
        return false;
    }
    fin >> setw(32) >> label >> emergencyTripsLeft;
    if (!stringEquals(label, "EMERGENCY_TRIPS")){
        return false;
    }
    if (playerFloor< 1||playerFloor>NUM_FLOORS||playerRoom < 1||playerRoom >ROOMS_PER_FLOOR){
        return false;
    }
    if (energy< 0||energy >MAX_ENERGY||time < 0 ||time>MAX_TIME){
        return false;}
    if (emergencyTripsLeft< 0||emergencyTripsLeft>3){
        return false;
    }

    fin>>setw(32)>> label >>inventoryCount;
    if (!stringEquals(label, "INVENTORY_COUNT")||inventoryCount < 0||inventoryCount>MAX_INVENTORY_CAPACITY){
        return false;}
    fin >> setw(32)>>label;
    if (!stringEquals(label, "INVENTORY")){
        return false;}
    for (int i = 0;i< MAX_INVENTORY_CAPACITY;i++){
        inventory[i] = ENT_NONE;}
    for (int i = 0; i< inventoryCount;i++){
        fin >> inventory[i];
    }

    fin >> setw(32) >> label;
    if (!stringEquals(label, "OBJECTIVES")){
        return false;
    }
    for (int i= 0; i< NUM_OBJECTIVES;i++){
        int x;
        fin >>x;
        objectives[i] = (x==1);}

    for (int i =0; i <TOTAL_ROOMS; i++){
        int f,r,count;
        fin >> setw(32) >> label >> f >> r >> count;
        if (!stringEquals(label, "ROOM")||fin.fail()){
            return false;}
        if (f < 1 || f> NUM_FLOORS|| r < 1 || r>ROOMS_PER_FLOOR ||count < 0 ||count > MAX_ENTITIES_PER_ROOM){
            return false;
        }
        for (int k = 0; k < MAX_ENTITIES_PER_ROOM; k++){
            roomEntities[f - 1][r - 1][k]= ENT_NONE;}
        for (int k = 0; k < count; k++){
            fin >> roomEntities[f - 1][r - 1][k];
        }
        entityCounts[f - 1][r - 1] = count;
    }

    if (fin.fail())
    {
        return false;
    }

    fin.close();
    return true;
}

void writeLine(ofstream& fout, const char* text, bool done, int points)
{
    if (done){
        fout << "  [X] ";}
    else{
        fout << "  [ ] ";}
    fout << left<<setw(28)<< text;
    if (done){
        fout <<"+" << points;}
    else{
        fout << "0";}
    fout << endl;
}

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    ofstream fout(filename);
    if (!fout.is_open()){
        cout << "Error: could not write " << filename << endl;
        return;}

    fout << "******************************************" << endl;
    fout << "      THE LAST TRAIN - GAME SUMMARY" << endl;
    fout << "******************************************" << endl;

    if (victory){
        fout << "Result        : VICTORY" << endl;}
    else{
        fout << "Result        : DEFEAT" << endl;
        if (remainingEnergy <= 0){
            fout << "Reason        : Energy ran out" <<endl;}
        else if(remainingTime<=0){
            fout << "Reason        : Time ran out" << endl;}}

    fout << "Final Score   : " <<score << " / 520"<< endl;
    fout << "Energy Left   : " << remainingEnergy<< " / " <<MAX_ENERGY<< endl;
    fout << "Time Left     : " << remainingTime<< " / "<< MAX_TIME<< endl;
    fout<<endl;

    fout <<"Objective Checklist:"<< endl;
    writeLine(fout,"Master Key collected",objectives[OBJ_MASTER_KEY],SCORE_KEY_COLLECT);
    writeLine(fout, "Clue digit 4 found", objectives[OBJ_CLUE_4],SCORE_CLUE_FOUND);
    writeLine(fout, "Clue digit 2 found", objectives[OBJ_CLUE_2],SCORE_CLUE_FOUND);
    writeLine(fout, "Clue digit 7 found", objectives[OBJ_CLUE_7],SCORE_CLUE_FOUND);
    writeLine(fout,"Cabinet unlocked (427)",objectives[OBJ_CABINET_UNLOCKED], SCORE_CABINET_UNLOCK);
    writeLine(fout, "Train Key acquired", objectives[OBJ_TRAIN_KEY], SCORE_TRAIN_KEY);
    writeLine(fout,"Passenger rescued", objectives[OBJ_PASSENGER_RESCUED],SCORE_RESCUE_PASSENGER);
    writeLine(fout, "Cat secured",objectives[OBJ_CAT_SECURED],SCORE_SECURE_CAT);
    writeLine(fout, "Fuse installed",objectives[OBJ_FUSE_INSTALLED],SCORE_INSTALL_FUSE);
    writeLine(fout,"Lift Pass collected", objectives[OBJ_LIFT_PASS],SCORE_LIFT_PASS);
    writeLine(fout,"Train prepared and boarded",objectives[OBJ_TRAIN_PREPARED],SCORE_PREPARE_TRAIN);
    writeLine(fout,"Full mission victory bonus",objectives[OBJ_MISSION_WON], SCORE_MISSION_VICTORY);
    fout << endl;

    
    int total = 0;// session audit: add up points from the checklist and compare
    if (objectives[OBJ_MASTER_KEY])total += SCORE_KEY_COLLECT;
    if (objectives[OBJ_CLUE_4]) total+= SCORE_CLUE_FOUND;
    if (objectives[OBJ_CLUE_2]) total+= SCORE_CLUE_FOUND;
    if (objectives[OBJ_CLUE_7]) total+=SCORE_CLUE_FOUND;
    if (objectives[OBJ_CABINET_UNLOCKED]) total+= SCORE_CABINET_UNLOCK;
    if (objectives[OBJ_TRAIN_KEY]) total +=SCORE_TRAIN_KEY;
    if (objectives[OBJ_PASSENGER_RESCUED]) total+= SCORE_RESCUE_PASSENGER;
    if (objectives[OBJ_CAT_SECURED]) total +=SCORE_SECURE_CAT;
    if (objectives[OBJ_FUSE_INSTALLED]) total+= SCORE_INSTALL_FUSE;
    if (objectives[OBJ_LIFT_PASS]) total +=SCORE_LIFT_PASS;
    if (objectives[OBJ_TRAIN_PREPARED]) total+= SCORE_PREPARE_TRAIN;
    if (objectives[OBJ_MISSION_WON]) total+= SCORE_MISSION_VICTORY;

    fout << "Session Audit:"<< endl;
    fout << "  Points from checklist : "<<total<< endl;
    fout<<"  Final score           : " <<score<< endl;
    if (total==score){
        fout << "  Score check           : OK" <<endl;}
    else{
        fout<<"  Score check           : MISMATCH"<< endl;}
    fout << "------------------------------------------"<< endl;
    fout.close();
}
