#include "kv_store.h"
#include <sstream>

using namespace std;

KVStore ::KVStore(const string &fileName){

    filename=fileName;
}

void KVStore::set(const string&key,const string&value){

    lock_guard<mutex>lock(mtx);

    store[key]=value;

    return;
}

string KVStore::get(const string &key){

    lock_guard<mutex>lock(mtx);

    auto it=store.find(key);

    if(it!=store.end()) return it->second;

    return "Key Not Found";
}

bool KVStore::remove(const string &key){

    lock_guard<mutex>lock(mtx);

    return store.erase(key)>0;
}

int KVStore::count(){

    std::lock_guard<std::mutex>lock(mtx);

    return store.size();
}

bool KVStore::exists(const std::string &key){

    std::lock_guard<mutex>lock(mtx);

    return store.find(key)!=store.end();
}


vector<std::string>KVStore ::keys(){

    vector<string>result;

    std::lock_guard<std::mutex>lock(mtx);

    for(const auto &p:store){

        result.push_back(p.first);
    }

    return result;

}

void KVStore::clear(){

    std::lock_guard<std::mutex>lock(mtx);

    store.clear();

    return;

}

void KVStore::save(){

    std::lock_guard<std::mutex>lock(mtx);

    saveToDisk(store,filename);
}


void KVStore::load(){

    std::lock_guard<std::mutex> lock(mtx);

    loadFromDisk(store,filename);
}

string KVStore::serialize(){

    lock_guard<mutex>lock(mtx);

    string result;

    for(const auto &p:store){

        result+=p.first+" "+p.second+"\n";
    }

    return result;
}

void KVStore::deserialize(const string &data){
    
    lock_guard<mutex> lock(mtx);

    store.clear();

    stringstream ss(data);

    string line;

    while(getline(ss,line)){

        if(line.empty())
            continue;

        stringstream parser(line);

        string key,value;

        parser>>key>>value;

        store[key]=value;
    }

    saveToDisk(store,filename);
}