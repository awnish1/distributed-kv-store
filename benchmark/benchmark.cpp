#include <iostream>
#include<vector>
#include<algorithm>
#include<chrono>
#include<thread>

#include<mutex>
#include<condition_variable>

#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "../client/sharding.h"


using namespace std;

int readyThread=0; //for removing warmup and connection time
int totalClients=10;

mutex barrierMutex;
condition_variable barrierCV;

//for finding overall latecies

vector<double>allLatencies;
mutex latencyMutex;

chrono::steady_clock::time_point globalStart;

bool latency(int testingSocket,string &message,int limit,vector<double>&latencies){

    for(int i=0;i<limit;i++){

    auto start=chrono::steady_clock::now();

    if(send(testingSocket,message.c_str(),message.size(),0)<0){

        cerr<<"Send Failed\n";
        // close(testingSocket);
        return false;
    };

    char buffer[1024]={0};

    int byteRecived=recv(testingSocket,buffer,sizeof(buffer)-1,0);

    if(byteRecived<0){

        cerr<<"Receive Failed\n";
        // close(testingSocket);
        return false;
    }

    if(byteRecived==0){

        cerr<<"Server closed connection without replying\n";
        // close(testingSocket);
        return false;

    }
    
    buffer[byteRecived]='\0';
    
    auto end=chrono::steady_clock::now();

    auto duration=chrono::duration<double,milli>(end-start).count();

    latencies[i]=duration;
}

    return true;
}

void runClient(int clientId){

    string message="GET benchmark_key";

    int testingSocket=socket(AF_INET,SOCK_STREAM,0);

   if(testingSocket<0) {
        cerr<<"Socket creation failed\n";
        return ;
    }

   sockaddr_in serverAddress{};

   int port=getServerPort("benchmark_key");

   serverAddress.sin_family=AF_INET;
   serverAddress.sin_port=htons(port);
   
   if(inet_pton(AF_INET,"127.0.0.1",&serverAddress.sin_addr)<=0){

    cerr<<"Invalid Address";
    close(testingSocket);
    return ;
   }

   if(connect(testingSocket,(sockaddr*)&serverAddress,sizeof(serverAddress))<0){

        cerr<<"Connection failed\n";
        close(testingSocket);
        return ;
    }

    //benchmark part

    int warmUplimit=100;
    vector<double>WarmUplatencies(100);

    if(!latency(testingSocket,message,warmUplimit,WarmUplatencies)){

        cerr<<"Latency messurement failed for warmup \n";
        close(testingSocket);
        return ;
    };

    // WarmUplatencies.erase();

    //warmup done

    {
        unique_lock<mutex>lock(barrierMutex);

        readyThread++;

        if(readyThread==totalClients){

            globalStart=chrono::steady_clock::now();
            barrierCV.notify_all();
        }

        else{
            barrierCV.wait(lock,[]{
                return readyThread==totalClients;
            });
        }

    }
    
    int mesauredLimit=1000;
    
    vector<double>mesauredLatencies(mesauredLimit);

    auto benchmarkStart=chrono::steady_clock::now();

    if(!latency(testingSocket,message,mesauredLimit,mesauredLatencies)){

        cerr<<"Latency messurement failed\n";
        close(testingSocket);
        return ;
    };

    auto benchmarkend=chrono::steady_clock::now();

    //commented individual client as we need aggeregated

    // double sum=0.0;
    // for(double l:mesauredLatencies) sum+=l;

    // //latency parameters
    // double avgLatency,P95,P99,throughput;

    // avgLatency=sum/mesauredLimit;
    
    // //for P95
    // sort(mesauredLatencies.begin(),mesauredLatencies.end());

    // P95=mesauredLatencies[950-1];

    // P99=mesauredLatencies[990-1];

    // //for throughput

    // double totalTime=chrono::duration<double>(benchmarkend-benchmarkStart).count(); 

    // throughput=mesauredLimit/totalTime;

    // cout<<"Benchmark Parameters for client "<<clientId<<" :"<<endl;
    // cout<<"Avergae Latency : "<<avgLatency<<endl;
    // cout<<"P95 score : "<<P95<<endl;
    // cout<<"P99 score : "<<P99<<endl;
    // cout<<"ThroughPut : "<<throughput<<"ops/sec"<<endl<<endl;

    {
        lock_guard<mutex>lock(latencyMutex);

        allLatencies.insert(allLatencies.end(),mesauredLatencies.begin(),mesauredLatencies.end());
    }


    close(testingSocket);

}

int main(){

    int concurrencyLimit=10;

   vector<thread>clients;

//    auto globalStart=chrono::steady_clock::now();

   for(int i=0;i<concurrencyLimit;i++){

    clients.emplace_back(runClient,i+1);
   }

   for(auto &client:clients){

    client.join();
   }

   auto globalEnd=chrono::steady_clock::now();

   double globalTime=chrono::duration<double>(globalEnd-globalStart).count();

   //benchmark paramters

   double overallAverage,overallP95,overallP99,overallThroughput;

   double sum=0.0;

   for(double latency:allLatencies) sum+=latency;

   overallAverage=sum/allLatencies.size();

   sort(allLatencies.begin(),allLatencies.end());

   overallP95=allLatencies[(int)(allLatencies.size()*0.95)-1];

   overallP99=allLatencies[(int)(allLatencies.size()*0.99)-1];

    overallThroughput=(concurrencyLimit*1000)/globalTime;

    cout<<"Overall Avg Latency : "<<overallAverage<<"ms"<<endl;
    cout<<"Overall P95 Latency : "<<overallP95<<"ms"<<endl;
    cout<<"Overall P99 Latency : "<<overallP99<<"ms"<<endl;


   cout<<"Overall Aggregate Throughput : "<< overallThroughput<< " ops/sec\n";


   return 0;

}
