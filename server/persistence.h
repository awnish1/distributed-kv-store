#ifndef PERSISTENCE_H

#define PERSISTENCE_H

#include <string>
#include <unordered_map>

void saveToDisk(const std::unordered_map<std::string,std::string>&store,const std::string& filename);

void loadFromDisk(std::unordered_map<std::string,std::string>&store,const std::string& filename);

#endif
