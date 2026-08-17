#include "client.h"


void handleClientRequest(int client_socket){
    string client_uid="";

    char inptline[1024]={0};
    if(read(client_socket,inptline,1024)<=0){
        close(client_socket);
        return;
    }
    cout<<"got peer request for "<<inptline<<endl;
    vector<string> inpt = splitString(string(inptline),"$$");

    if(inpt[0] == "get_chunk_vector"){
        string filename = inpt[1];
        vector<int> chnkvec = fileChunkInfo[filename];
        string tmp="";
        for(auto i:chnkvec) tmp+=to_string(i);
        write(client_socket,&tmp[0],tmp.size());
    }

    else if(inpt[0]=="get_chunk"){
        //inpt = [get_chunk, filename, to_string(chunkNum), destination]
        string filepath = fileToFilePath[inpt[1]];
        ll chunkNum = stoll(inpt[2]);
        sendChunk(&filepath[0],chunkNum,client_socket);

    }
    else if(inpt[0]=="get_file_path"){
        string filepath = fileToFilePath[inpt[1]];
        write(client_socket,&filepath[0],strlen(filepath.c_str()));
    }
    else{
        write(client_socket,"Wrong command",14);
    }
    close(client_socket);
}

string connectToPeer(char* serverPeerIP,char* serverPortIP,string command){

    cout<<"Connect to "<<serverPeerIP<<" "<<serverPortIP<<" "<<" for cmd "<<command<<endl;
    int peersock = 0;
    struct sockaddr_in peer_serv_addr;

    peersock = socket(AF_INET,SOCK_STREAM,0);
    if(peersock<0){
        cout<<"Error in socket creation in connectToPeer\n";
        return "aa";
    }

    peer_serv_addr.sin_family = AF_INET;
    int peerPort = stoi(string(serverPortIP));
    peer_serv_addr.sin_port = htons(peerPort);

    inet_pton(AF_INET,serverPeerIP,&peer_serv_addr.sin_addr);

    connect(peersock,(struct sockaddr*)&peer_serv_addr,sizeof(peer_serv_addr));

    string curcmd = splitString(command,"$$")[0];

    if(curcmd == "get_chunk_vector"){
        
        send(peersock,&command[0],strlen(&command[0]),MSG_NOSIGNAL);
        
        char server_reply[10000]={0};
        read(peersock,server_reply,10000);
        close(peersock);
        return string(server_reply);
    }

    else if(curcmd == "get_chunk"){
        //"get_chunk $$ filename $$ to_string(chunkNum) $$ destination

        send(peersock,&command[0],strlen(&command[0]),MSG_NOSIGNAL);

        vector<string> cmdtokens = splitString(command,"$$");

        string despath = cmdtokens[3];

        ll chunkNum = stoll(cmdtokens[2]);
        writeChunk(peersock,chunkNum,&despath[0]);

        return "ss";
    }

    else if(curcmd=="get_file_path"){
        send(peersock,&command[0],strlen(&command[0]),MSG_NOSIGNAL);
        char server_reply[10000]={0};
        read(peersock,server_reply,10000);

        fileToFilePath[splitString(command,"$$").back()] = string(server_reply);
    }

    close(peersock);
    return "aa";
}


void* runAsServer(void* arg){

    int server_socket;
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    int opt = 1;

    if((server_socket = socket(AF_INET,SOCK_STREAM,0))==0){
        perror("Error in creating socket in runAsServer\n");
        exit(1);
    }

    setsockopt(server_socket,SOL_SOCKET,SO_REUSEPORT,&opt,sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_port = htons(stoi(peer_port));

    inet_pton(AF_INET,&peer_ip[0],&address.sin_addr);

    bind(server_socket,(struct sockaddr*)&address,sizeof(address));

    listen(server_socket,3);

    while(1){
        int client_socket;

        if((client_socket=accept(server_socket,(struct sockaddr*)&address,(socklen_t*)&addrlen))<0){
            perror("Acceptance error\n");
        }
        thread(handleClientRequest,client_socket).detach();
    }
    close(server_socket);

}