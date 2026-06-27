#ifndef KV_STORE_H
#define KV_STORE_H

#include<string>
#include<unordered_map>
#include <mutex>
#include <vector>

#include "persistence.h"

class KVStore{

    private:

    std::unordered_map<std::string,std::string>store;

    std::mutex mtx;

    std::string filename;

    public:

    explicit KVStore(const std::string &fileName);

    void set(const std::string&key,const std::string&value);

    std::string get(const std::string &key);

    std::vector<std::string> keys();

    bool remove(const std::string &key);

    int count();

    bool exists(const std::string &key);

    void clear();

    void save();

    void load();

    std::string serialize();
    void deserialize(const std::string &data);
};

#endif