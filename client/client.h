#pragma once

#include <bits/stdc++.h>
#include <arpa/inet.h> 
#include <sys/socket.h> 
#include <unistd.h>
#include <pthread.h>
#include <openssl/sha.h>

using namespace std;

#define FILE_SEGMENT_SZ 524288
#define ll long long
#define SIZE 32768
extern string peer_ip;
extern string peer_port ;
extern string tracker_ip ; 
extern string tracker_port ;
extern bool loggedIn;
extern bool isCorruptedFile;


extern unordered_map<string, string> downloadedFiles;
extern unordered_map<string,unordered_map<string,bool>> isUploaded; // group : {filename : bool}
extern unordered_map<string,string> fileToFilePath;
extern unordered_map<string,vector<int>> fileChunkInfo; //filename : int (if a[i]=1 means seg present)
extern vector<string> curFilePiecewiseHash;
extern vector<vector<string>> curDownFileChunks; //ith chunk is available at peer(s) having Address serverPeerIP



void* runAsServer(void*);
int processCMD(vector<string>,int);
int uploadFile(vector<string>,int);
int downloadFile(vector<string>,int);
vector<string> splitString(string,string);
void setChunkVector(string,long long,long long,bool);
string getFileHash(char*);
long long file_size(char*);
string getHash(char*);
string connectToPeer(char*,char*,string);
void* runAsServer(void*);
void sendChunk(char*,int,int);
int writeChunk(int ,ll ,char*);
void getStringHash(string,string&);
