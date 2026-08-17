#include "tracker.h"
using namespace std;


int main(int argc,char* argv[]){
    // ./a.out tracker_ip tracker_port
    string tracker_ip = argv[1];
    int tracker_port = atoi(argv[2]);

    struct sockaddr_in tracker_addr;

    int tracker_socket=socket(AF_INET,SOCK_STREAM,0);
    if(tracker_socket<0){
        perror("Error opening socket");
        exit(1);
    }

    int option = 1;
    setsockopt(tracker_socket,SOL_SOCKET,SO_REUSEPORT,&option,sizeof(option));

    tracker_addr.sin_family = AF_INET;
    tracker_addr.sin_port = htons(tracker_port);

    inet_pton(AF_INET,&tracker_ip[0],&tracker_addr.sin_addr);

    /* bind socket to this port number on this machine */

     if (bind(tracker_socket, (struct sockaddr *) &tracker_addr, sizeof(tracker_addr)) < 0) {
            perror("ERROR on binding");
            exit(1);
        }

    listen(tracker_socket,5);
        
    int add_sz=sizeof(tracker_addr);

    while(1){
        cout<<"Waiting for cli\n";
        int cli_socket = accept(tracker_socket,(struct sockaddr*)&tracker_addr,(socklen_t *)&add_sz);
        if(cli_socket<0){
            perror("Error on accept");
            exit(1);
        }

        thread(handle_conn,cli_socket).detach();

    }
}

