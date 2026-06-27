#include "heartbeat.h"

#include <iostream>
#include <thread>
#include <chrono>
#include<vector>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "kv_store.h"
#include "replication.h"

using namespace std;

unordered_map<int,bool>serverStatus;
mutex heartbeatMutex;

bool recoveryDone=false;

void heartbeatLoop(int myPort,KVStore &database){

    vector<int>allPorts={5001,5002,5003};

    while(true){

        for(int port:allPorts){

            if (port==myPort)
                continue;

            int sock=socket(AF_INET,SOCK_STREAM,0);

            if(sock<0) continue;

            sockaddr_in serverAddress{};
            serverAddress.sin_family=AF_INET;
            serverAddress.sin_port=htons(port);

            if(inet_pton(AF_INET,"127.0.0.1",&serverAddress.sin_addr)<=0){
                close(sock);
                continue;
            }

            bool alive=false;

            if(connect(sock,(sockaddr*)&serverAddress,sizeof(serverAddress))==0){
                
                string ping = "PING";

                if(send(sock,ping.c_str(),ping.size(),0)>0){

                char buffer[16] = {0};

                int bytesReceived=recv(sock, buffer, sizeof(buffer)-1,0);

                if(bytesReceived>0){

                    buffer[bytesReceived]='\0';

                if(string(buffer)=="PONG"){

                    alive=true;
            }
        }
    }
}

    close(sock);


            bool shouldAvailable=false;
            bool wasAlive;

            {
                lock_guard<mutex>lock(heartbeatMutex);
                wasAlive=serverStatus[port];
                serverStatus[port]=alive;

                if(!wasAlive && alive && !recoveryDone){

                    shouldAvailable=true;
                    
                }
             }

        if(shouldAvailable){
            cout<<"{Recovery Syncing from replica...}\n";
                    
            if(syncFromReplica(database,myPort)){

            cout<<"{Recovery Sunchronization completed ...}\n";

            {
                lock_guard<mutex>lock(heartbeatMutex);
                recoveryDone=true;}
            }
        }

            if(alive)
                cout<<"[Heartbeat] Server "<<port<<" is ALIVE\n";
            else
                cout<<"[Heartbeat] Server "<<port <<" is DOWN\n";
        }

        this_thread::sleep_for(chrono::seconds(5));
    }

    
}

bool isServerAlive(int port){

    lock_guard<mutex>lock(heartbeatMutex);

    auto it=serverStatus.find(port);

    if(it==serverStatus.end()) return true; //staring condition

    return it->second;
}