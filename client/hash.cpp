#include "client.h"

long long file_size(char* path){
    FILE* fp=fopen(path,"rb");

    long size=-1;
    if(fp){
        fseek(fp,0,SEEK_END);
        size=ftell(fp);
        fclose(fp);
    }
    else{
        cout<<"File not found\n";
        return -1;
    }
    return size;
}

void getStringHash(string segmentString,string& hash){
    unsigned char md[20];

    if(!SHA1(reinterpret_cast<const unsigned char*>(&segmentString[0]),segmentString.length(),md))
        cout<<"Hashing error\n";
    else{
        for(int i=0;i<20;i++){
            char buf[3];
            sprintf(buf,"%02x",md[i]&0xff);
            hash+=string(buf);
        }
    }
    hash+="$$";
}

string getHash(char* path){
    int i,accum;
    FILE* fp1;

    ll filesize = file_size(path);
    cout<<"hi\n";
    if(filesize==-1)
        return "$";
    
        int segments = filesize/FILE_SEGMENT_SZ + 1;  //+1 is because if filesize is not exactly divisible by FILE_SEG_SIZE
        char line[SIZE+1];
        string hash="";

        fp1 = fopen(path,"rb");
        //cout<<"hi\n";

        if(fp1){
            for(i=0;i<segments;i++){
                accum=0;
                string segmentString;

                int rc;

                while(accum < FILE_SEGMENT_SZ && (rc = fread(line,1,min(SIZE-1,FILE_SEGMENT_SZ-accum),fp1))){
                    //line[rc]='\0';
                    //accum=strlen(line);
                    accum+=rc;
                    segmentString.append(line,rc);
                    memset(line,0,sizeof(line));
                }
                cout<<"going to getStringHash\n";
                getStringHash(segmentString,hash);
            }
        fclose(fp1);
        }
        else
            cout<<"File not found\n";
        hash.pop_back();
        hash.pop_back();
        return hash;
}


string getFileHash(char* path){
    ostringstream buf;
    ifstream input(path);
    buf << input.rdbuf(); 
    string contents = buf.str(),hash;

    unsigned char md[SHA256_DIGEST_LENGTH];

    if(!SHA256(reinterpret_cast<const unsigned char*>(&contents[0]),contents.length(),md)){
        cout<<"Hashing error\n";
    }
    else{

        for(int i=0;i<SHA256_DIGEST_LENGTH;i++){
            char buf[3];
            sprintf(buf,"%02x",md[i]&0xff);
            hash+=string(buf);
        }
    }
    return hash;
}