/* SPDX-License-Identifier: MIT */
/* A short-lived process for the isolated QNX lifecycle test. No diagnostics. */
#include "gauge_core.h"
#include "methanol_park.h"
#include <arpa/inet.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static volatile sig_atomic_t stopped;
static void finish(int sig) { (void)sig; stopped=1; }

int main(int argc, char **argv) {
    if(argc==9 && !strcmp(argv[8],"--me-park")){
        me_park_report r={60001,ME_PARK_MAGIC,1};
        if(write(1,&r,sizeof r)!=(ssize_t)sizeof r)return 5;
        usleep(700000);
        return 0;
    }
    if(argc!=8 || strcmp(argv[1],"--host") || *argv[2] || strcmp(argv[3],"--session") ||
       strcmp(argv[4],"--signals") || strcmp(argv[6],"--udp-port") || strcmp(argv[7],"61001"))return 1;
    unsigned mask=(unsigned)strtoul(argv[5],NULL,10);
    int first=mask==((1u<<BD_ETHANOL)|(1u<<BD_FUEL_LEVEL));
    if(!first && mask!=(1u<<BD_ETHANOL))return 2;
    if(signal(SIGTERM,finish)==SIG_ERR)return 3;
    struct sockaddr_in addr;
    memset(&addr,0,sizeof addr);
    addr.sin_family=AF_INET;
    addr.sin_port=htons(61001);
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    bd_frame frame;
    memset(&frame,0,sizeof frame);
    frame.sent_ms=first?10000:53000;
    frame.valid=mask;
    frame.value[BD_ETHANOL]=first?25:30;
    frame.value[BD_FUEL_LEVEL]=50;
    char packet[BD_MAX_PACKET];
    int size=bd_encode(&frame,packet,sizeof packet);
    int sender=socket(AF_INET,SOCK_DGRAM,0);
    if(sender<0 || size<=0 || sendto(sender,packet,size,0,(struct sockaddr*)&addr,sizeof addr)!=size)return 4;
    close(sender);
    if(first)usleep(600000);
    else for(unsigned i=0;i<1000 && !stopped;++i)usleep(10000);
    return 0;
}
