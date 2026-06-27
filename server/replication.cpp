#include "replication.h"
#include "heartbeat.h"

#include <iostream>
#include <cstring>
#include <string>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>


using namespace std;

int getReplicaPort(int myPort){

    switch(myPort){

        case 5001:
            return 5002;

        case 5002:
            return 5003;

        default:
            return 5001;
    }
}

bool replicateCommand(const std::string &message,int replicaPort){


    int replicaSocket=socket(AF_INET,SOCK_STREAM,0);

    if(replicaSocket<0){

        cerr<<"Relication socket creation failed\n";

        return false;
    }

    sockaddr_in replicaServerAddress{};

    replicaServerAddress.sin_family=AF_INET;

    if(inet_pton(AF_INET,"127.0.0.1",&replicaServerAddress.sin_addr)<=0){

        cerr<<"Invalid Relica Address \n";

        close(replicaSocket);
        return false;
    }

    replicaServerAddress.sin_port=htons(replicaPort);
    
    if(connect(replicaSocket,(sockaddr*)&replicaServerAddress,sizeof(replicaServerAddress))<0){

        cerr<<"Connection to Replica Server Failed \n";

        close(replicaSocket);
        return false;
    }

    int byteSent=send(replicaSocket,message.c_str(),message.size(),0);

    if(byteSent<0){

        cerr<<"Replication send failed \n";

        close(replicaSocket);

        return false;
    }

    char buffer[1024]={0};

    int bytebytesReceived=recv(replicaSocket,buffer,sizeof(buffer)-1,0);

    if(bytebytesReceived<=0){

        cerr<<"Replication receive failed\n";

        close(replicaSocket);

        return false;
    }

    buffer[bytebytesReceived]='\0';

    if(string(buffer)!="OK"){

    cerr<<"Replica returned an error\n";

    close(replicaSocket);

    return false;
    }

    close(replicaSocket);

    return true;
}

bool replicateIfAlive(const std::string &message, int myPort){

    int replicaPort=getReplicaPort(myPort);

    if(!isServerAlive(replicaPort)){
        return false;
    }

    return replicateCommand(message,replicaPort);
}

int getRecoverySourcePort(int myPort){

    switch(myPort){

        case 5001:
            return 5003;

        case 5002:
            return 5001;

        default:
            return 5002;
    }
}

bool syncFromReplica(KVStore &database,int myPort){

    int replicaSocket=socket(AF_INET,SOCK_STREAM,0);

    if(replicaSocket<0){

        cerr<<"Relication socket creation failed\n";

        return false;
    }

    sockaddr_in replicaServerAddress{};

    replicaServerAddress.sin_family=AF_INET;

    if(inet_pton(AF_INET,"127.0.0.1",&replicaServerAddress.sin_addr)<=0){

        cerr<<"Invalid Relica Address \n";

        close(replicaSocket);
        return false;
    }

    int recoveryPort=getRecoverySourcePort(myPort);

    replicaServerAddress.sin_port=htons(recoveryPort);
    
    if(connect(replicaSocket,(sockaddr*)&replicaServerAddress,sizeof(replicaServerAddress))<0){

        cerr<<"Connection to Replica Server Failed \n";

        close(replicaSocket);
        return false;
    }

    string request="SYNC_REQUEST";

    int byteSent=send(replicaSocket,request.c_str(),request.size(),0);

    if(byteSent<0){

        cerr<<"SYNC_REQUEST send failed \n";

        close(replicaSocket);

        return false;
    }

    char buffer[4096]={0};

    int bytebytesReceived=recv(replicaSocket,buffer,sizeof(buffer)-1,0);

    if(bytebytesReceived<=0){

        cerr<<"SYNC_REQUEST receive failed\n";

        close(replicaSocket);

        return false;
    }

    buffer[bytebytesReceived]='\0';

    database.deserialize(buffer);

    close(replicaSocket);

    return true;
}
