#include "logger.h"

#include <iostream>
#include<fstream>
#include <ctime>

std::mutex logMutex;

void logMessage(const std::string &message){

    std::lock_guard<std::mutex> lock(logMutex);

    std::ofstream logFile("server/server.log",std::ios::app);

    if(!logFile){
        std::cerr<<"Failed to open log file\n";
        return;
    }

    char buffer[100];

    std::time_t now=std::time(nullptr);

    std::tm localTime;
    localtime_r(&now,&localTime);

    std::strftime(buffer,sizeof(buffer), "%Y-%m-%d %H:%M:%S",&localTime);

    logFile<<"["<<buffer<<"] "<< message<<'\n';

    logFile.close();

    return;

}