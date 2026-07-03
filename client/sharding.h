#ifndef SHARDING_H
#define SHARDING_H

#include <string>

int getServerPort(const std::string &key);
int getReplicaPort(int primaryPort);

int getMethod(int n);

#endif