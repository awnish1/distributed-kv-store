#ifndef PARSER_H
#define PARSER_H

#include <string>

struct Command{

    std::string operation;
    std::string key;
    std::string value;

};

Command parseCommand(const std::string &input);

#endif