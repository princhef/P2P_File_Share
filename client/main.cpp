#include "client.h"
using namespace std;


string peer_ip;
string peer_port ;
string tracker_ip ; 
string tracker_port ;
bool loggedIn;

bool isCorruptedFile;


unordered_map<string, string> downloadedFiles;
unordered_map<string,unordered_map<string,bool>> isUploaded; // group : {filename : bool}
unordered_map<string,string> fileToFilePath;
unordered_map<string,vector<int>> fileChunkInfo; //filename : int (if a[i]=1 means seg present)
vector<string> curFilePiecewiseHash;
vector<vector<string>> curDownFileChunks; //ith chunk is available at peer(s) having Address serverPeerIP


int main(int argc, char* argv[]){

    if(argc!=5){
        cout<<"Wrong Arguments <peer ip> <peer port> <tracker ip> <tracker port>\n";
        return 0;
    }

    peer_ip = argv[1];
    peer_port = argv[2];
    tracker_ip = argv[3]; 
    tracker_port = argv[4];

    int sock = 0;
    struct sockaddr_in serv_addr;
    pthread_t serverThread;

    if((sock = socket(AF_INET,SOCK_STREAM,0))<0){
        perror("Socket not created");
        exit(1);
    }

    //for handling queries from other peers
    if(pthread_create(&serverThread,NULL,runAsServer,NULL) == -1){
        perror("Pthread not created");
        exit(1);
    }

    //connect to tracker
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(stoi(tracker_port));

    inet_pton(AF_INET,&tracker_ip[0],&serv_addr.sin_addr);

    if(connect(sock,(struct sockaddr*)&serv_addr, sizeof(serv_addr))<0){
        perror("Cannot connect to tracker");
        exit(1);
    }


    loggedIn = 0;
    //handle cluent queries
    while(1){
        
        cout<< " >> ";
        string inputline,s;
        getline(cin,inputline);

        stringstream ss(inputline);
        vector<string> inpt;
        while(ss >> s) 
            inpt.push_back(s);
        
        
        if(inpt[0]=="exit" || inpt[0]=="quit") break;

        if(inpt[0]=="login" && loggedIn){
            cout<<"already logged in \n";
            continue;
        }

        if(inpt[0] != "login" && inpt[0] !="create_user" && !loggedIn){
            cout<<" Login or create accouont\n";
            continue;

        }
        
        
        if(send(sock,&inputline[0],strlen(&inputline[0]),MSG_NOSIGNAL)==-1){
            cout<<"Error sending to tracker\n";
            continue;
        }

        processCMD(inpt,sock);
    }

    close(sock);
    return 0;

}