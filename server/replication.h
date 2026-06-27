#ifndef REPLICATION_H
#define REPLICATION_H

#include <string>

#include "kv_store.h"

int getReplicaPort(int myPort);

bool replicateCommand(const std::string &message,int replicaPort);
bool replicateIfAlive(const std::string &message, int myPort);
bool syncFromReplica(KVStore &database, int myPort);
int getRecoverySourcePort(int myPort);

#endif