/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <stdlib.h>
#include "methanol_native.h"

#define CHECK(x) do { if (!(x)) { printf("menative failed line %d\n", __LINE__); return 1; } } while (0)

static bool waitExit(MEthanolNative &app, uint64_t now) {
    for (unsigned i=0; i<300 && app.needs_reap(); ++i) {
        if(usleep(10000)<0) perror("waitExit");
        app.receive(now);
    }
    return !app.needs_reap();
}

extern "C" int main() {
    sockaddr_in addr;
    memset(&addr,0,sizeof addr);
    addr.sin_family=AF_INET;
    addr.sin_port=htons(61001);
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    sockaddr *target=reinterpret_cast<sockaddr*>(&addr);
    int busy=socket(AF_INET,SOCK_DGRAM,0);
    CHECK(busy>=0 && bind(busy,target,sizeof addr)==0);
    MEthanolNative app("/proc/boot/mepeer","/tmp/menative.prefs",61001);
    CHECK(!app.init());
    app.context(true,true,true,false,false,1000);
    CHECK(app.wantsWorker());
    app.tick(3000);
    close(busy);
    app.tick(3001);
    CHECK(!app.needs_reap());
    app.tick(10000);
    CHECK(app.needs_reap());

    for (unsigned i=0; i<50 && !app.state.ethanol.valid; ++i) {
        usleep(10000);
        app.receive(10001);
    }
    CHECK(app.state.ethanol.valid && app.state.ethanol.value==25 && app.state.level.valid);
    app.state.active_confirmed=app.state.tank_confirmed=1;
    CHECK(waitExit(app,11000));
    CHECK(!app.state.ethanol.valid && !app.state.level.valid);
    CHECK(!app.state.active_confirmed && !app.state.tank_confirmed);
    app.tick(11001);
    CHECK(!app.needs_reap());
    app.context(true,true,true,false,true,12000);
    app.tick(50000);
    CHECK(!app.needs_reap());
    app.context(true,true,true,false,false,51000);
    CHECK(app.wantsWorker() && app.state.opened==51000);
    app.state.prefs.level_manual=1;
    app.tick(53000);
    CHECK(app.needs_reap());
    for (unsigned i=0; i<100 && !app.state.ethanol.valid; ++i) {
        usleep(10000);
        app.receive(53001);
    }
    CHECK(app.state.ethanol.valid && app.state.ethanol.value==30 && !app.state.level.valid);
    app.context(true,false,true,false,false,53002);
    CHECK(!app.state.ethanol.valid && !app.wantsWorker());
    CHECK(waitExit(app,54000));
    app.monitorPark();
    app.context(true,true,false,false,false,58000);
    app.tick(60000);
    CHECK(app.needs_reap()&&!app.verified(60000));
    for(unsigned i=0;i<50&&!app.readPark(60002);++i)usleep(10000);
    CHECK(app.verified(60002));
    CHECK(!app.readPark(61201));
    app.shutdown();
    CHECK(waitExit(app,62000));
    puts("MEthanol private Park pipe and expiry passed");
    puts("MEthanol worker recovery passed");
    return 0;
}
