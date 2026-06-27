#include "persistence.h"

#include <fstream>
#include<iostream>

using namespace std;

void saveToDisk(const unordered_map<string,string>&store,const string& filename){


    ofstream outFile(filename);

    if(!outFile){

        cerr<<"Failed to open database file for writting \n";
        return;
    }

    for(const auto& pair:store){
    
        outFile<<pair.first<<" "<<pair.second<<endl;
    }

    outFile.close();

}


void loadFromDisk(unordered_map<string,string> &store,const string& filename){

    ifstream inFile(filename);

    if(!inFile){
        
        cerr<<"Failed to open database file for reading or taking input\n";

        return;
    }

    string key;
    string value;

    while(inFile>>key>>value){

        store[key]=value;
    }

    inFile.close();
}