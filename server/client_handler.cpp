#include "client_handler.h"

#include <iostream>
#include <sys/socket.h>
#include <unistd.h>

#include "parser.h"
#include "logger.h"
#include "replication.h"

using namespace std;

void handleClient(int clientSocket, KVStore &database,int myPort){

    logMessage("Client Connected");

    while(true){ //for client session

    char buffer[1024]={0};

    size_t bufferSize=sizeof(buffer);

    int bytesReceived=recv(clientSocket,buffer,bufferSize-1,0); //have waiting period also

    if(bytesReceived<0){

        cerr<<"Receive Failed \n";
        logMessage("Receive Failed");

        break;
    }

    if(bytesReceived==0){

        cout<<"Client disconnected\n";
        logMessage("Client Disconnected");
        break;
    }

    buffer[bytesReceived]='\0';

    Command cmd=parseCommand(buffer);

    if(cmd.operation!="PING"){

        cout<<"Client Request : "<<buffer<< endl;

        logMessage(buffer);
}

    string response;
    
    if(cmd.operation=="SET" || cmd.operation=="Set"){

        database.set(cmd.key,cmd.value);

        database.save();

        string replicaCommand="REPL_SET "+cmd.key+" "+cmd.value;

        if(!replicateIfAlive(replicaCommand,myPort)){

        response = "Stored Locally. Replica Server is DOWN or Replication Failed.";
        logMessage("Replication failed for key: " + cmd.key);

        }     

        else{

            response="OK";
        }
    }


    else if(cmd.operation=="GET" || cmd.operation=="Get"){
        
        response=database.get(cmd.key);
    }

    else if(cmd.operation=="DELETE" || cmd.operation=="Delete"){
        
        if(database.remove(cmd.key)){

            database.save();
        
            string replicaCommand="REPL_DELETE "+cmd.key;

            if(!replicateIfAlive(replicaCommand,myPort)){

                response = "Deleted Locally. Replica Server is DOWN or Replication Failed.";
                logMessage("Replication failed for key: "+cmd.key);
            }

            else{

                response="Deleted";
            }
        }

        else{

            response="Key Not Found";
        }
    }

    else if(cmd.operation=="COUNT"){


        response=to_string(database.count());
    }

    else if(cmd.operation=="EXISTS"){

        if(database.exists(cmd.key)){

            response="YES";
        }

        else{

            response="NO";
        }
        
    }

    else if(cmd.operation=="KEYS"){

        vector<string>allKeys=database.keys();

        if(allKeys.empty()) response="No Keys Found\n";

        else{

            for(const auto&key:allKeys){

                response+=key;
                response+="\n";
            }
        }
    }

    else if(cmd.operation=="CLEAR"){

        database.clear();
        database.save();

        string replicaCommand="REPL_CLEAR";

        if(!replicateIfAlive(replicaCommand,myPort)){

            response = "Cleared Locally.Replica Server is DOWN or Replication Failed.";
            logMessage("Replication failed for CLEAR");
        }

        else{
            response = "OK";
        }
    }

    else if(cmd.operation=="REPL_SET"){

        database.set(cmd.key,cmd.value);
        database.save();

        response="OK";
    }

    else if(cmd.operation=="REPL_DELETE"){

        if(database.remove(cmd.key)){
            database.save();
        }

        response="OK";
    }

    else if(cmd.operation=="REPL_CLEAR"){

        database.clear();
        database.save();

        response = "OK";
    }

    else if(cmd.operation=="SYNC_REQUEST"){

        response = database.serialize();
    }

    else if(cmd.operation=="PING"){

        response="PONG";
        send(clientSocket,response.c_str(),response.size(),0);
        close(clientSocket);

        return;
    }

    else{

        response="Invalid Command";
    }


    int bytesSent=send(clientSocket,response.c_str(),response.size(),0);

    if(bytesSent<0){

        cerr<<"Send failed\n";
        logMessage("Send Failed");

        break;
    }

    cout<<"Sent "<<bytesSent<<" bytes to client.\n";

    }

    close(clientSocket);
}