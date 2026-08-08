#include <iostream>
#include <cstring>
#include<string>

// Socket headers
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <thread>
#include <functional>  

#include "kv_store.h"
#include "client_handler.h"
#include "logger.h"
#include "heartbeat.h"
#include "thread_pool.h"


using namespace std;

int main(int argc,char *argv[]){

    if (argc!=2){
        cerr<<"Usage: ./server_app <port>\n";
        return 1;
    } 
    
    int port=stoi(argv[1]);

    string databaseFile="server/database"+to_string(port)+".txt";

    KVStore database(databaseFile);

    database.load();

    int serverSocket=socket(AF_INET,SOCK_STREAM,0);

    if(serverSocket==-1){

        cerr<<"Socket creation failed\n";
        return 1;
    }

    cout<<"Server Socket FD : "<<serverSocket<<endl;

    sockaddr_in serverAddress{};

    serverAddress.sin_family=AF_INET;
    serverAddress.sin_port=htons(port);

    serverAddress.sin_addr.s_addr=INADDR_ANY;

    int opt = 1;

    setsockopt(serverSocket,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));

    if(::bind(serverSocket,(sockaddr*)&serverAddress,sizeof(serverAddress))<0){

        cerr<<"Bind Failed";

        return 1;
    }

    //listen part

    if(listen(serverSocket,SOMAXCONN)){

        cerr<<"Listen Failed\n";
        return 1;
    }

    cout<<"Server is listening on port "<<port<<"...\n";

    logMessage("Server Started");

    thread heartbeatThread(heartbeatLoop,port,ref(database));
    heartbeatThread.detach();
    

    //Client side

    sockaddr_in clientAddress{};
    socklen_t clientSize=sizeof(clientAddress);

    cout<<"Waiting for client..."<<endl;

    ThreadPool pool(14,database,port);

    while(true){ //for server session

    int clientSocket=accept(serverSocket,(sockaddr*)&clientAddress,&clientSize);

    if(clientSocket<0){

        cerr<<"Accept failed\n";

        logMessage("Accept failed for Client");


        return 1;
    }

    logMessage("Accepted Client");

    cout<<"clientSocket fd : "<<clientSocket<<endl;

    pool.enqueue(clientSocket);

    }

    close(serverSocket);

    return 0;

}
