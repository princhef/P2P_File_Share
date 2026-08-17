#include "tracker.h"
using namespace std;



unordered_map<string,bool> isLoggedIn;
unordered_map<string,string> loginCreds;
unordered_map<string,string> unameToPort;
vector<string> allGroups;
unordered_map<string,string> grpAdmins;
unordered_map<string,string> piecewiseHash;
unordered_map<string,string> fileSize;


unordered_map<string,set<string>> groupMembers;
unordered_map<string,set<string>> grpPendingRequests;
unordered_map<string,unordered_map<string,set<string>>> seederList; //group ->{filename -> {node}}

bool pathExists(const string& s){
    struct stat tmp;
    return stat(s.c_str(),&tmp)==0;
}

vector<string> splitString(string str,string delim){
    vector<string> res;

    size_t pos = 0;
    while((pos=str.find(delim)) != string::npos){
        string t = str.substr(0,pos);
        res.push_back(t);
        str.erase(0,pos+delim.length());
        //cout<<"in split string\n";
    }
    if(str.size()) res.push_back(str);
    return res;
}

int createUser(vector<string> inpt){
    string username = inpt[1];
    string password = inpt[2];

    if(loginCreds.find(username) == loginCreds.end()) loginCreds[username] = password;
    else return 0;
    return 1;
}

int validateLogin(vector<string> inpt){
    string username = inpt[1];
    string password = inpt[2];

    if(loginCreds.find(username)==loginCreds.end() || loginCreds[username]!=password )
        return -1;
    
    if(isLoggedIn[username]==1) return 0;

    isLoggedIn[username] = 1;

    return 1;
}


void uploadFile(vector<string> inpt,int client_socket,string client_uid){
    //inpt - upload_file​ <file_path> <group_id​>   
    if(inpt.size()!=3){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    if(groupMembers.find(inpt[2])==groupMembers.end())
        write(client_socket,"Group does not exists",22);
    else if(groupMembers[inpt[2]].find(client_uid) == groupMembers[inpt[2]].end())
        write(client_socket,"You are not in the group",24);
    else if(!pathExists(inpt[1]))
        write(client_socket,"File does not exist",20);
    else{

        char fileDetails[50000] = {0};

        write(client_socket,"Uploading file",15);

        if(read(client_socket,fileDetails,50000)){

            if(string(fileDetails)=="error") return;

            cout<<fileDetails<<endl;

            vector<string> fdet = splitString(string(fileDetails),"$$");

            //cout<<"xyz\n";
            //fdet = [filepath, peer address, file size, file hash, piecewise hash1,piecewise hash2,....] 

            string filename = splitString(string(fdet[0]),"/").back();

            //cout<<"xyz\n";

            string hashOfPieces = "";
            for(size_t i=4; i <fdet.size(); i++){
                hashOfPieces+=fdet[i];
                if(i!=fdet.size()-1) hashOfPieces+="$$";
            }
            piecewiseHash[filename] = hashOfPieces;
            //cout<<"stored hashofpieces in map\n";

            if(seederList[inpt[2]].find(filename) != seederList[inpt[2]].end())
                seederList[inpt[2]][filename].insert(client_uid);
            else
                seederList[inpt[2]].insert({filename,{client_uid}});

            //cout<<"stored seederList in map\n";
            
            fileSize[filename] = fdet[2];
            write(client_socket,"Uploaded",8);

        }
    }
}




void downloadFile(vector<string> inpt,int client_socket,string client_uid){
    // inpt - download_file​ <group_id> <file_name> <destination_path>
    if(inpt.size()!=4){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    if(groupMembers.find(inpt[1])==groupMembers.end())
        write(client_socket,"Group does not exists",22);
    
    else if(groupMembers[inpt[1]].find(client_uid) == groupMembers[inpt[1]].end())
        write(client_socket,"You are not in the group",24);
    
    else if(!pathExists(inpt[3]))
        write(client_socket,"Directory does not exist",20);
    else{
        char fileDetails[500000]={0};
        write(client_socket,"Downloading",11);

        // fileDetails = [filename, destination, group id]

        if(read(client_socket,fileDetails,50000)){
            
            vector<string> fdet = splitString(string(fileDetails),"$$");

            string ans="";
            if(seederList[inpt[1]].find(fdet[0])!=seederList[inpt[1]].end()){
                for(auto i: seederList[inpt[1]][fdet[0]]){
                    if(isLoggedIn[i])
                        ans+=unameToPort[i]+"$$";
                }
                
                ans+=fileSize[fdet[0]];
                write(client_socket,&ans[0],ans.length());

                char tmp[5];
                read(client_socket,tmp,5);

                write(client_socket,&piecewiseHash[fdet[0]][0],piecewiseHash[fdet[0]].length());

                seederList[inpt[1]][inpt[2]].insert(client_uid);
            }
        }
        else 
            write(client_socket,"File does not exist",20);
    }
}

int create_group(vector<string> inpt,int client_socket,string client_uid){
    //inpt - [create_group gid] 
    if(inpt.size()!=2){
        write(client_socket,"Invalid Argument Count",23);
        return -10;
    }

    for(auto i:allGroups) 
        if(i==inpt[1])
            return -1;
    
    grpAdmins[inpt[1]] = client_uid;
    allGroups.push_back(inpt[1]);
    groupMembers[inpt[1]].insert(client_uid); 
    return 0;
}



void list_groups(vector<string> inpt,int client_socket){
//inpt - [list_groups];
    if(inpt.size()!=1){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }
    

    //check if needed
    char tmp[5];
    read(client_socket,tmp,5);

    if(allGroups.size()==0){
        write(client_socket,"No groups exists",17);
        return;
    }
    
    //write(client_socket,"The groups are:",16);
    string ans="";
    for(int i=0;i<allGroups.size();i++){
        ans += allGroups[i]+"$$";
    }
    write(client_socket,&ans[0],ans.length());
}



void join_group(vector<string> inpt,int client_socket,string client_uid){
    //inpt - [join_group gid]
    if(inpt.size()!=2){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    //write(client_socket,"Joining:",8);

    if(grpAdmins.find(inpt[1])==grpAdmins.end())
        write(client_socket,"Invalid Group Id",17);
    else if(groupMembers[inpt[1]].find(client_uid)==groupMembers[inpt[1]].end()){
        grpPendingRequests[inpt[1]].insert(client_uid);
        write(client_socket,"Group request sent",19);
    }
    else
        write(client_socket,"Already inside group",21);

}


void list_requests(vector<string> inpt,int client_socket,string client_uid){
    // inpt - [list_requests groupid]
    if(inpt.size()!=2){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    //write(client_socket,"Group requests:",16);

    if(grpAdmins.find(inpt[1])==grpAdmins.end())
        write(client_socket,"Group Does not Exist",21);
    else if(grpAdmins[inpt[1]]!=client_uid)
        write(client_socket,"You are not the group admin",28);
    else if(grpPendingRequests[inpt[1]].size()==0)
        write(client_socket,"No Pending Requests",20);
    else{
        string ans="";
        for(auto i = grpPendingRequests[inpt[1]].begin();i!=grpPendingRequests[inpt[1]].end();i++){
            ans+=string(*i)+"$$";
        }
        write(client_socket,&ans[0],ans.length());

    }

}




void accept_request(vector<string> inpt,int client_socket,string client_uid){
    // inpt - [accept_request groupid user_id]
    if(inpt.size()!=3){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    //write(client_socket,"Accepting request",18);

    //check if needed
    char tmp[5];
    read(client_socket,tmp,5);

    if(grpAdmins.find(inpt[1]) == grpAdmins.end())
        write(client_socket,"Wrong Group Id",15);
    else if(grpAdmins[inpt[1]]!=client_uid)
        write(client_socket,"You are not group admin",24);
    else{
        //for(auto i:grpPendingRequests[inpt[1]]){
            
            //if(grpPendingRequests[inpt[1]].find(inpt[2])!=grpPendingRequests[inpt[1]].end()){

                grpPendingRequests[inpt[1]].erase(inpt[2]);
                groupMembers[inpt[1]].insert(inpt[2]);
            //}

            write(client_socket,"Request accepted",17);
    }
}

void leave_group(vector<string> inpt,int client_socket,string client_uid){
    // inpt - [leave_group groupid]
    if(inpt.size()!=2){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    if(grpAdmins.find(inpt[1])==grpAdmins.end())
        write(client_socket,"Wrong Group Id",15);
    
    else if(groupMembers[inpt[1]].find(client_uid)!= groupMembers[inpt[1]].end()){
        if(grpAdmins[inpt[1]]==client_uid)
            write(client_socket,"Group admin can't leave group",30);
        else{
            groupMembers[inpt[1]].erase(client_uid);
            write(client_socket,"Left Group",11);
        }
    }
    else   
        write(client_socket,"You are not in the group",25);

}


void list_files(vector<string> inpt,int client_socket){
    // inpt - list_files​ <group_id>
    if(inpt.size()!=2){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    //check if needed
    char tmp[5];
    read(client_socket,tmp,5);

    if(grpAdmins.find(inpt[1])==grpAdmins.end())
        write(client_socket,"Wrong Group Id",15);
    
    else if(seederList[inpt[1]].size()==0)
        write(client_socket,"No files exist",15);
    else{

        string ans="";

        for(auto i:seederList[inpt[1]])
            ans+=i.first+"$$";

        //write(client_socket,"The list of files are : ",25);
        write(client_socket,&ans[0],ans.size());
    }
}

void stop_share(vector<string> inpt,int client_socket,string client_uid){
    // inpt - stop_share ​<group_id> <file_name>
    if(inpt.size()!=3){
        write(client_socket,"Wrong Argument Count",21);
        return;
    }

    if(grpAdmins.find(inpt[1])==grpAdmins.end())
        write(client_socket,"Wrong Group Id",15);
    
    else if(seederList[inpt[1]].find(inpt[2]) == seederList[inpt[1]].end())
        write(client_socket,"File not present in group",26);
    else{
        seederList[inpt[1]][inpt[2]].erase(client_uid);
        if(seederList[inpt[1]][inpt[2]].size() == 0)
            seederList[inpt[1]].erase(inpt[2]);
        
        write(client_socket,"File sharing stopped",21);
    }
}






void handle_conn(int client_socket){
    string client_uid="";
    string client_gid="";

    while(1){
        char buffer[1024]={0};

        cout<<"Client received\n";
        
        int n1= read(client_socket,buffer,1024);
        cout<<n1<<endl;
        if(n1<=1){
            cout<<"hi";
            isLoggedIn[client_uid] = 0;
            close(client_socket);
            break;
        }

        string tmp;
        string input = string(buffer);
        stringstream ss(input);
        vector<string> inpt;

        while(ss >> tmp) inpt.push_back(tmp);

        if(inpt[0]=="create_user"){

            if(inpt.size()!=3){
                write(client_socket,"Wrong Argument Count",21);
                continue;
            } 

            int x= createUser(inpt);

            if(x==0)
                write(client_socket,"User already exists",20);
            else
                write(client_socket,"Account has been created successfully",38);
        }

        else if(inpt[0]=="login"){

            if(inpt.size()!=3){
                write(client_socket,"Wrong Argument Count",21);
                continue;
            }
            
            int x = validateLogin(inpt);
            if(x==-1)
                write(client_socket,"Wrong Credentials",18);
            else if(x==0)
                write(client_socket,"Already logged in",17);
            else {
                write(client_socket,"Login Successful",17);
                client_uid = inpt[1];
                char buff[96];
                read(client_socket,buff,96);
                string peerAddress = string(buff);
                unameToPort[client_uid] = peerAddress;

            }
                
        }

        else if(inpt[0]=="logout"){
            isLoggedIn[client_uid] = 0;
            write(client_socket,"Logged Out Successfully",24);
            
        }

        else if(inpt[0]=="upload_file"){
            uploadFile(inpt,client_socket,client_uid);
        }

        else if(inpt[0]=="download_file"){
            downloadFile(inpt,client_socket,client_uid);

        }

        else if(inpt[0]=="create_group"){
            
            int x= create_group(inpt,client_socket,client_uid);

            if(x==-1) write(client_socket,"Group already exists",21);
            else if(x==0){
                client_gid = inpt[1];
                write(client_socket,"Group created",14);
            }
        }

        else if(inpt[0]=="list_groups"){
            list_groups(inpt,client_socket);
        }

        else if(inpt[0]=="join_group"){
            join_group(inpt,client_socket,client_uid);
        }

        else if(inpt[0]=="list_requests"){
            list_requests(inpt,client_socket,client_uid);
        }
        
        else if(inpt[0]=="accept_request"){
            accept_request(inpt,client_socket,client_uid);
        }

        else if(inpt[0]=="leave_group"){
            leave_group(inpt,client_socket,client_uid);
        }

        else if(inpt[0]=="list_files"){
            list_files(inpt,client_socket);
        }

        else if(inpt[0]=="stop_share"){
            stop_share(inpt,client_socket,client_uid);
        }

        else if(inpt[0]=="show_downloads"){
            //to be done!!
        }

        else{
            write(client_socket,"WRONG COMMAND",14);
        }


    }
}