#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <mutex>

extern std::mutex logMutex;

void logMessage(const std::string &message);

#endif