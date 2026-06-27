#ifndef HEARTBEAT_H
#define HEARTBEAT_H

#include "kv_store.h"
#include <unordered_map>
#include <mutex>

extern std::unordered_map<int,bool> serverStatus;
extern std::mutex heartbeatMutex;

extern bool recoveryDone;

void heartbeatLoop(int myPort,KVStore &database);
bool isServerAlive(int port);



#endif