#include "sharding.h"
#include <functional>

int getServerPort(const std::string &key){

    std::hash<std::string>hasher;

    size_t h=hasher(key);

    switch(h%3){

        case 0: return 5001;
        case 1: return 5002;
        default: return 5003;
    }

    
}

int getReplicaPort(int primaryPort){

    switch(primaryPort){

        case 5001:
            return 5002;

        case 5002:
            return 5003;

        default:
            return 5001;
    }
}