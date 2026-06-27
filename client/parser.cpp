#include "parser.h"

#include <sstream>

Command parseCommand(const std::string &input)
{
    Command cmd;

    std::stringstream ss(input);

    ss>>cmd.operation;
    ss>>cmd.key;
    ss>>cmd.value;

    return cmd;
}