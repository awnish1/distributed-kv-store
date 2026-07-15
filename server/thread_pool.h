#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <queue>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include "kv_store.h"

class ThreadPool{

    private:

    KVStore &database;

    int port;

    std::mutex queueMutex;
    std::queue<int>clientQueue;
    std::condition_variable cv;
    std::vector<std::thread>workers;

    bool stop=false;

    void workerThread();

    public:

    ThreadPool(int numThread,KVStore & database,int port);

    void enqueue(int clientSocket);
    ~ThreadPool();
};

#endif