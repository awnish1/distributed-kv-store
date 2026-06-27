#include <iostream>
#include<vector>
#include<cstring>
#include <unordered_set>
#include <sstream>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "parser.h"
#include "sharding.h"

using namespace std;

bool sendRequest(const string&message,int serverPort,string& response){

    //client socket

    int clientSocket=socket(AF_INET,SOCK_STREAM,0);

    if(clientSocket<0){

        cout<<"Socket Creation failed \n";
        return false;
    }

    sockaddr_in serverAddress{};

    serverAddress.sin_family=AF_INET;
    serverAddress.sin_port=htons(serverPort);

    if(inet_pton(AF_INET,"127.0.0.1",&serverAddress.sin_addr)<=0){

        cerr<<"Invalid address \n";
        close(clientSocket);
        return false;
    }

    if(connect(clientSocket,(sockaddr*)&serverAddress,sizeof(serverAddress))<0){

        cerr<<"Connection failed\n";
        close(clientSocket);
        return false;
    }

    int bytesSent=send(clientSocket,message.c_str(),message.size(),0);

    if(bytesSent<0){

        cerr<<"Send failed\n";
        close(clientSocket);
        return false;
    }

    char buffer[1024]={0};

    int bytesReceived=recv(clientSocket,buffer,sizeof(buffer)-1,0);

    if(bytesReceived<0){

        cerr<<"Receive failed\n";
        close(clientSocket);
        return false;
    }

    if(bytesReceived==0){

        cerr<<"Server closed connection without replying\n";
        close(clientSocket);
        return false;
    }

    buffer[bytesReceived]='\0';

    response=buffer;

    close(clientSocket);

    return true;
}

bool broadcastRequest(const string &message,const vector<int>&serverPorts,vector<string> &responses){

    responses.clear();

    for(int port: serverPorts){

        string response;

        if(!sendRequest(message,port,response)){
            return false;
        }

        responses.push_back(response);
    }

    return true;
};

int main(){

    vector<int>serverPorts={5001,5002,5003};
    
    while(true){

    string message,response;

    cout<<"Enter Command : ";

    getline(cin,message);

    Command cmd=parseCommand(message);

    if(message=="EXIT"){

        cout<<"Closing Connection... \n";

        break;
    }

    int serverPort=-1;

    if(cmd.operation=="SET" || cmd.operation=="DELETE" || cmd.operation=="EXISTS"){

        serverPort=getServerPort(cmd.key);
        cout<<"Routing key '"<<cmd.key<< "' to server "<<serverPort<<endl;

        if(!sendRequest(message,serverPort,response)) continue;
    }

    else if(cmd.operation=="GET"){

        serverPort = getServerPort(cmd.key);

        cout<<"Routing key '"<< cmd.key<< "' to server "<<serverPort<<endl;

        if(!sendRequest(message, serverPort, response)){

            int replicaPort=getReplicaPort(serverPort);

            cout<<"Primary server unavailable.\n";
            cout<<"Trying replica server "<<replicaPort <<"...\n";

            if(!sendRequest(message,replicaPort,response)){

                cout<<"Replica server also unavailable.\n";
                continue;
            }
        }
    }

    else if(cmd.operation=="COUNT"){

        vector<string>responses;

        if(!broadcastRequest(message,serverPorts,responses)) continue;

        int count=0;

        for(const auto&r:responses){

            count+=stoi(r);
        }

        response=to_string(count);
    }

    else if(cmd.operation=="KEYS"){

        vector<string>responses;
        unordered_set<string>uniqueKeys;


        if(!broadcastRequest(message,serverPorts,responses))
            continue;

        for(const auto &r : responses){

            stringstream ss(r);
            string key;

            while(getline(ss,key)){

            if(!key.empty() && key!="No Keys Found")
                uniqueKeys.insert(key);
            }
        }

        if(uniqueKeys.empty()){

        response = "No Keys Found";
    }

    else{

        for(const auto &key : uniqueKeys){

            response += key;
            response += "\n";
        }
    }
}

    else if(cmd.operation=="CLEAR"){

        vector<string> responses;

        if(!broadcastRequest(message, serverPorts, responses))
            continue;

        bool success=true;

    for(const auto &r:responses){

        if(r!="OK"){
            success=false;
            break;
        }
    }

        if(success)
            response="OK";
        else
            response="ERROR";
    }

    else{
        cout<<"Invalid command\n";
        continue;
    }

    cout<<"Sent: "<<message<<endl;

    cout<<"Server replied: "<<response<<endl;
    
}

    return 0;

}
