#include "thread_pool.h"
#include "client_handler.h"

#include <iostream> 

using namespace std;

ThreadPool::ThreadPool(int numThreads,KVStore& database,int port):database(database),port(port){

    for(int i=0;i<numThreads;i++){
        
        workers.emplace_back(&ThreadPool::workerThread,this);
    }

}

ThreadPool::~ThreadPool(){

    {
    lock_guard<mutex> lock(queueMutex);
    stop = true;}

    cv.notify_all();

    for(auto &worker:workers){
    if(worker.joinable())
        worker.join();
}
}

void ThreadPool::enqueue(int clientSocket){

    {lock_guard<mutex>lock(queueMutex);
    clientQueue.push(clientSocket);}
    cv.notify_one(); 
}

void ThreadPool::workerThread(){

    while(true){

        unique_lock<mutex>lock(queueMutex);

        cv.wait(lock,[this]{
            return stop || !clientQueue.empty();
        });

        if(stop && clientQueue.empty()) return;

        int clientSocket=clientQueue.front();
        clientQueue.pop();

        lock.unlock();

        handleClient(clientSocket,database,port);
    }
}