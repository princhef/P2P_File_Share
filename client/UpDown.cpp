#include "client.h"


struct peerFileDetails{
    string serverPeerIP;
    string filename;
    ll filesize;
};

struct reqdChunkDetails{
    string serverPeerIP;
    string filename;
    ll chunkNum;
    string destination;
};



void sendChunk(char* filepath,int chunkNum,int client_socket){
    std::ifstream fp1(filepath,std::ios::in|std::ios::binary);
    fp1.seekg(chunkNum*FILE_SEGMENT_SZ,fp1.beg);

    char buffer[FILE_SEGMENT_SZ]={0};
    int rc=0;
    string sent="";

    fp1.read(buffer,sizeof(buffer));
    int count  = fp1.gcount();

    rc = send(client_socket,buffer,count,0);

    if(rc==-1){
        cout<<"file not sent in sendChunk\n";
        exit(1);
    }
    fp1.close();
}


int writeChunk(int peersock,ll chunkNum,char* filepath){
    int n,tot=0;
    char buffer[FILE_SEGMENT_SZ];

    string content="";

    while(tot<FILE_SEGMENT_SZ){
        //n=read(peersock,buffer,FILE_SEGMENT_SZ-1);
        n=read(peersock,buffer,FILE_SEGMENT_SZ-tot);
        
        if(n<=0) break;

        //buffer[n]=0;
        fstream outfile(filepath,std::fstream::in |std::fstream::out |std::fstream::binary);
        outfile.seekp(chunkNum*FILE_SEGMENT_SZ+tot,ios::beg);
        outfile.write(buffer,n);
        outfile.close();

        //content+=buffer;
        content.append(buffer,n);
        tot+=n;
        bzero(buffer,FILE_SEGMENT_SZ);
    }
    cout<<"received and written chunk "<<chunkNum<<endl;
    string hash="";
    getStringHash(content,hash);
    hash.pop_back();
    hash.pop_back();
    cout<<"hash of seg "<<chunkNum<<" is "<<hash<<endl;
    if(hash!=curFilePiecewiseHash[chunkNum])
        isCorruptedFile = 1;
    string filename = splitString(string(filepath),"/").back();
    setChunkVector(filename,chunkNum,chunkNum,0);
    return 0;
}


void getChunkInfo(peerFileDetails* pf){

    vector<string> serverPeerAddress = splitString(string(pf->serverPeerIP),":");
    string command="get_chunk_vector$$"+string(pf->filename);
    string response = connectToPeer(&serverPeerAddress[0][0],&serverPeerAddress[1][0],command);

    for(int i=0;i<curDownFileChunks.size();i++){
        if(response[i]=='1')
            curDownFileChunks[i].push_back(string(pf->serverPeerIP));
            //ith chunk is available at Peer having Address serverPeerIP
    }

    delete pf;
}



void setChunkVector(string filename,long long l,long long r,bool isUpload){
    if(isUpload){
        vector<int> tmp(r-l+1,1);
        fileChunkInfo[filename] = tmp;
    }
    else{
        fileChunkInfo[filename][l]=1;
    }
}


void getChunk(reqdChunkDetails* reqdChunk){
    string filename = reqdChunk->filename;
    vector<string> serverPeerIP = splitString(reqdChunk->serverPeerIP,":");
    ll chunkNum = reqdChunk->chunkNum;
    string destination = reqdChunk -> destination;
    string command = "get_chunk$$"+filename+"$$"+to_string(chunkNum)+"$$"+destination;

    connectToPeer(&serverPeerIP[0][0],&serverPeerIP[1][0],command);
    delete reqdChunk;
}




void piecewiseAlgo(vector<string> inpt,vector<string> peers){
    // inpt = [command, group id, filename, destination]


    ll filesize = stoll(peers.back());
    peers.pop_back();
    ll segments = filesize/FILE_SEGMENT_SZ+1;
    curDownFileChunks.clear();
    curDownFileChunks.resize(segments);

    vector<thread> threads,threads2;

    //check which chunk is available to which of the peers
    for(int i=0;i<peers.size();i++){
        peerFileDetails* pf = new peerFileDetails();
        pf->filename = inpt[2];
        pf->serverPeerIP = peers[i];
        pf->filesize = segments;
        threads.push_back(thread(getChunkInfo,pf));    
    }

    for(auto it=threads.begin();it!=threads.end();it++)
        if(it->joinable()) it->join();
    
    for(int i=0;i<curDownFileChunks.size();i++){
        if(curDownFileChunks[i].size()==0){ //no peer has this chunk
            cout<<"All parts of file not available\n";
            return;
        }
    }

    cout<<"All chunks available rest for 5s\n";
    sleep(5);

    threads.clear();
    srand((unsigned)time(0));

    ll segmentsReceived = 0;

    string des_path = inpt[3]+"/"+inpt[2];
    FILE* fp = fopen(&des_path[0],"r+");
    if(fp!=0){
        cout<<"File already exists\n";
        fclose(fp);
        return;
    }

    string ss(filesize,'\0');
    fstream in(&des_path[0],ios::out|ios::binary);
    //in.write(ss.c_str(),strlen(ss.c_str()));
    in.write(ss.c_str(),ss.size());
    in.close();

    cout<<"file opened and set to null, rest for 5s\n";
    sleep(5);

    //fileChunkInfo stores whether a segement has arrived to me  ; intiailly i have no segment 
    fileChunkInfo[inpt[2]].resize(segments,0);
    isCorruptedFile = 0;

    //check if needed
    vector<int> tmp(segments,0);
    fileChunkInfo[inpt[2]] = tmp;

    string peerToGetFilePath;

    //requests each segment
    while(segmentsReceived < segments){
        ll randompiece;

        while(1){

            //selects a random segment number
            randompiece = rand()%segments;

            //if the chunk has arrived then check for next segment else break of loop; randompiece stores the seg no not arrived
            if(fileChunkInfo[inpt[2]][randompiece]==0) break;
        }
        
        //gets the peers that have the random seg with them
        ll peersWithThisPiece = curDownFileChunks[randompiece].size();

        //randomly select 1 peer among the available peers
        string randompeer = curDownFileChunks[randompiece][rand()%peersWithThisPiece];


        reqdChunkDetails* req = new reqdChunkDetails();
        req->filename = inpt[2];
        req->serverPeerIP = randompeer;
        req->chunkNum = randompiece;
        req->destination = inpt[3]+"/"+inpt[2];

        //update that chunk has now come
        fileChunkInfo[inpt[2]][randompiece] = 1;

        cout<<"rest 5s then going to get "<<randompiece<<" from client "<<randompeer<<endl;
        sleep(5);
        //thread will get the chunk
        threads2.push_back(thread(getChunk,req));
        segmentsReceived++;
        peerToGetFilePath = randompeer;
    }

    for(auto it =threads2.begin(); it!=threads2.end();it++)
        if(it->joinable()) it->join();
    
    if(isCorruptedFile)
        cout<<"Download completed but file corrupt\n";
    else
        cout<<"Download complete with no corruption\n";
    downloadedFiles.insert({inpt[2],inpt[1]});

    vector<string> serverAddress = splitString(peerToGetFilePath,":");
    //connectToPeer(&serverAddress[0][0],&serverAddress[1][0],"get_file_path$$"+inpt[2]);

}


int downloadFile(vector<string> inpt,int sock){
    // inpt -  download_file​ <group_id> <file_name> <destination_path>
    
    string fileDetails="";
    fileDetails+=inpt[2] + "$$";
    fileDetails+=inpt[3]+"$$";
    fileDetails+=inpt[1];

    if(send(sock,&fileDetails[0],strlen(&fileDetails[0]),MSG_NOSIGNAL)==-1){
        cout<<"Error sending to tracker\n";
        return 0;
    }

    char server_reply[500000];
    read(sock,server_reply,500000);
    if(string(server_reply) == "File does not exist"){
        cout<<server_reply<<endl;
        return 0;
    }

    cout<<server_reply<<endl<<endl;
    vector<string> peersWithFile = splitString(server_reply,"$$");
    
    char tmp[5];
    strcpy(tmp,"test");
    write(sock,tmp,5);

    bzero(server_reply,500000);
    read(sock,server_reply,500000);
    //vector<string> tmp = splitString(string(server_reply),"$$");

    cout<<server_reply<<endl<<endl;

    curFilePiecewiseHash = splitString(string(server_reply),"$$");

    for(auto i:curFilePiecewiseHash) cout<<i<<endl;

    for(int i=0;i<10;i++){
        cout<<"Waiting "<<i<<" for going to piecewisealgo\n";
        sleep(1);
    }

    piecewiseAlgo(inpt,peersWithFile);
    fileToFilePath[inpt[2]]=inpt[3]+"/"+inpt[2];
    return 0;


}


int uploadFile(vector<string> inpt,int sock){
    //inpt - upload_file​ <file_path> <group_id​>

    string fileDetails="";
    char* filepath = &inpt[1][0];

    string filename = splitString(string(filepath),"/").back();

    if(isUploaded[inpt[2]].find(filename)!=isUploaded[inpt[2]].end()){
        cout<<"File has already been upload\n";
        if(send(sock,"error",6,MSG_NOSIGNAL)==-1){
            cout<<"Can't send to tracker\n";
        }
        
            return 0;
    }

    isUploaded[inpt[2]][filename]=true;
    fileToFilePath[filename] = filepath;
    
    cout<<"going to piecewiseHash\n";
    string piecewiseHash = getHash(filepath);
    
    if(piecewiseHash == "$"){
        send(sock,"error",6,MSG_NOSIGNAL);
        return 0;
    }

    cout<<"going to getFileHash\n";

    string filehash = getFileHash(filepath);
    cout<<"going to getfilesize\n";

    string filesize = to_string(file_size(filepath));

    fileDetails+=string(filepath)+"$$";
    fileDetails+=peer_ip+":"+peer_port+"$$";
    fileDetails+=filesize+"$$";
    fileDetails+=filehash+"$$";
    fileDetails+=piecewiseHash;

    if(send(sock,&fileDetails[0],strlen(&fileDetails[0]),MSG_NOSIGNAL) == -1){
        cout<<"error\n";
        return 0;
    }

    char server_reply[100]={0};
    read(sock,server_reply,100);
    cout<<server_reply<<endl;

    setChunkVector(filename,0,stoll(filesize)/FILE_SEGMENT_SZ+1,1);
    return 0;
}