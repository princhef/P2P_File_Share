#include "client.h"
using namespace std;

vector<string> splitString(string address,string delim){
    
    vector<string> ans;

    int pos;
    while((pos=address.find(delim))!=string::npos){
        string tmp = address.substr(0,pos);
        ans.push_back(tmp);
        address.erase(0,pos+delim.length());
    }
    if(address.size()) ans.push_back(address);

    return ans;
}




int list_groups(int sock){
    char tmp[5];
    strcpy(tmp,"test");
    write(sock,tmp,5);

    char reply[10000];
    memset(reply,0,sizeof(reply));
    read(sock,reply,10000);

    vector<string> grps=splitString(string(reply),"$$");

    for(int i=0;i<grps.size();i++) 
        cout<<i<<" "<<grps[i]<<endl;
    
    return 0;
}

int list_requests(int sock){

    char reply[10000];
    memset(reply,0,10000);
    read(sock,reply,10000);

    vector<string> requests=splitString(string(reply),"$$");
    for(int i=0;i<requests.size();i++) 
        cout<<i<<" "<<requests[i]<<endl;
    
    return 0;
}

void accept_request(int sock){
    char tmp[5];
    strcpy(tmp,"test");
    write(sock,tmp,5);

    char resp[100];
    read(sock,resp,100);
    cout<<resp<<endl;
}

void leave_group(int sock){
    char resp[100];
    read(sock,resp,100);
    cout<<resp<<endl;
}

void list_files(int sock){
    char tmp[5];
    strcpy(tmp,"test");
    write(sock,tmp,5);

    char buffer[10000];
    bzero(buffer,10000);
    read(sock,buffer,10000);
    vector<string> files = splitString(string(buffer),"$$");
    
    for(auto i:files)
        cout<<i<<endl;
}

void show_downloads(){
    for(auto i:downloadedFiles)
        cout<<"[C] "<<i.second<<" "<<i.first<<endl;
}


//void uploadFile(vector<string>& inpt,int sock){}
//void downloadFile(vector<string>& inpt,int sock){}



int processCMD(vector<string> inpt,int sock){

    

    // if(string(server_reply) == "Wrong Argument Count"){
    //     cout<<server_reply<<endl;
    //     return 0;
    // }

    if(inpt[0]=="login"){
        char server_reply[100];
        bzero(server_reply,100);
        read(sock,server_reply,100);

        if(string(server_reply) != "Login Successful"){
            cout<<server_reply<<endl;
        }
        else{
            cout<<server_reply<<endl;
            loggedIn = true;
            string peerAddress = peer_ip + ":" + peer_port;
            write(sock,&peerAddress[0],peerAddress.length());
        }
    }

    else if(inpt[0] == "logout"){
        char server_reply[100];
        bzero(server_reply,100);
        read(sock,server_reply,100);
        loggedIn = 0;
        cout<<server_reply<<endl;

    }
        

    else if(inpt[0] == "upload_file"){

        char server_reply[100];
        bzero(server_reply,100);
        read(sock,server_reply,100);
        if(string(server_reply) != "Uploading file")
            cout<<server_reply<<endl;
        else{
            cout<<server_reply<<endl;
            uploadFile(inpt,sock);

        }
    }


    else if(inpt[0] == "download_file"){

        char server_reply[100];
        bzero(server_reply,100);
        read(sock,server_reply,100);

        if(string(server_reply) != "Downloading")
            cout<<server_reply<<endl;
        else if(downloadedFiles.find(inpt[2]) != downloadedFiles.end())
            cout<<"File already downloaded\n";
        else
            downloadFile(inpt,sock);
    }
    else if(inpt[0]=="create_group" || inpt[0]=="join_group"){
        char server_reply[100];
        bzero(server_reply,100);
        read(sock,server_reply,100);
        cout<<server_reply<<endl;
    }

    else if(inpt[0]=="list_groups")
        list_groups(sock);
    
    else if(inpt[0]=="list_requests")
        list_requests(sock);

    else if(inpt[0]=="accept_request")
        accept_request(sock);
    
    else if(inpt[0]=="leave_group")
        leave_group(sock);
    
    else if(inpt[0]=="list_files")
        list_files(sock);
    
    else if(inpt[0]=="stop_share"){
        char server_reply[100];
        bzero(server_reply,100);
        read(sock,server_reply,100);
        isUploaded[inpt[1]].erase(inpt[2]);  //check why stopshare not sent to tracker??
        cout<<server_reply<<endl;

    }
    
    else if(inpt[0]=="show_downloads")
        show_downloads();
    
    else if(inpt[0]=="create_user"){
        char server_reply[100];
        bzero(server_reply,100);
        read(sock,server_reply,100);
        cout<<server_reply<<endl;
    }

    
    else
        cout<<"Wrong Input. Type correct command\n";
        
    
    return 0;
}