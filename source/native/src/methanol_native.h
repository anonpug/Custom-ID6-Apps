/* SPDX-License-Identifier: MIT */
/* Native integration component. Include from the upstream PluginApp tick; not a standalone plugin. */
#ifndef METHANOL_NATIVE_H
#define METHANOL_NATIVE_H
#include "gauge_core.h"
#include "methanol_park.h"
#include "diagnostic_worker.h"
#include "worker_backoff.h"
#include "small_file.h"
#include "methanol_ui.h"
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
class MEthanolNative {
    int fd_; pid_t child_; bool stopping_; uint64_t retry_; unsigned port_, mask_; WorkerBackoff backoff_;
    const char *worker_, *prefs_path_; unsigned char saved_[ME_PREF_BYTES]; bool saved_valid_;
    MEthanolNative(const MEthanolNative&); MEthanolNative& operator=(const MEthanolNative&);
    bool monitor_;
    int park_fd_;
    uint64_t park_at_,after_;
    void closePark(){
        if(park_fd_>=0)close(park_fd_);
        park_fd_=-1;park_at_=0;
    }
    pid_t startMonitor(const char *host,const char *mask,const char *port,uint64_t now){
        int fds[2];
        closePark();
        if(pipe(fds)<0)return -1;
        pid_t child=-1;
        if(fcntl(fds[0],F_SETFL,O_NONBLOCK)==0 && fcntl(fds[0],F_SETFD,FD_CLOEXEC)==0 &&
           fcntl(fds[1],F_SETFL,O_NONBLOCK)==0){
            const char *args[]={worker_,"--host",host,"--session","--signals",mask,
                                "--udp-port",port,"--me-park",0};
            child=launch(args,fds[1]);
        }
        close(fds[1]);
        if(child<=0)close(fds[0]);
        else {park_fd_=fds[0];after_=now;}
        return child;
    }
    void stop() {closePark(); if(child_>0&&!stopping_){kill(child_,SIGTERM);stopping_=true;} me_invalidate_live(&state); }
    void drain(uint64_t now) {
        char buf[BD_MAX_PACKET+1];
        for(unsigned n=0;n<16&&fd_>=0;n++){
            const ssize_t len=recv(fd_,buf,sizeof buf,0); if(len<=0)break;
            bd_frame f;
            if(len>BD_MAX_PACKET||!bd_parse(buf,static_cast<size_t>(len),&f)||f.demo||!f.sent_ms||f.sent_ms>now||f.sent_ms<state.opened)continue;
            me_sample e=sample(f,BD_ETHANOL,now), l=sample(f,BD_FUEL_LEVEL,now);
            me_samples(&state,now,f.sent_ms,e,l);
        }
    }
    static me_sample sample(const bd_frame &f,unsigned i,uint64_t now){
        me_sample s; memset(&s,0,sizeof s);
        if(f.sent_ms>=f.age_ms[i]&&bd_is_fresh(&f,i,now-f.sent_ms)&&f.value[i]>=0&&f.value[i]<=100){s.value=f.value[i];s.at=f.sent_ms-f.age_ms[i];s.valid=1;}return s;
    }
public:
    me_state state;
    MEthanolNative(const char *worker,const char *prefs,unsigned reserved_port):fd_(-1),child_(-1),stopping_(false),retry_(0),port_(reserved_port),mask_(0),worker_(worker),prefs_path_(prefs),saved_valid_(false),monitor_(false),park_fd_(-1),park_at_(0),after_(0){me_init(&state);}
    ~MEthanolNative(){shutdown();}
    void monitorPark(){monitor_=true;}
    void invalidatePark(uint64_t now){park_at_=0;after_=now;}
    bool verified(uint64_t now)const{return me_park_fresh(park_at_,now);}
    bool readPark(uint64_t now){
        if(park_fd_<0 || child_<=0 || stopping_)return false;
        bool lost=state.parked&&!verified(now);
        for(unsigned i=0;i<16;++i){
            me_park_report r;
            ssize_t n=read(park_fd_,&r,sizeof r);
            if(n<0&&(errno==EAGAIN||errno==EWOULDBLOCK))return !lost&&verified(now);
            if(n!=(ssize_t)sizeof r||r.magic!=ME_PARK_MAGIC){closePark();stop();return false;}
            if(r.started<=after_||r.stationary!=1||!me_park_fresh(r.started,now)){
                lost=true;park_at_=0;
            }else park_at_=r.started;
            if(r.started>after_)after_=r.started;
        }
        park_at_=0;return false;
    }
    bool init(){
        if(fd_>=0)return true;
        unsigned char data[ME_PREF_BYTES]; FILE *f=fopen(prefs_path_,"rb");
        if(f){const size_t n=fread(data,1,sizeof data,f);bool ok=fgetc(f)==EOF&&!ferror(f);fclose(f);if(ok&&me_decode_prefs(data,static_cast<unsigned>(n),&state.prefs)&&n==sizeof data){memcpy(saved_,data,sizeof data);saved_valid_=true;}}
        return openReceiver();
    }
private:
    bool openReceiver(){
        if(port_<1024||port_==BD_UDP_PORT||port_>65535)return false;
        fd_=socket(AF_INET,SOCK_DGRAM,0);if(fd_<0)return false;
        struct sockaddr_in a;memset(&a,0,sizeof a);a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);a.sin_port=htons(static_cast<unsigned short>(port_));
        if(fcntl(fd_,F_SETFL,O_NONBLOCK)<0||fcntl(fd_,F_SETFD,FD_CLOEXEC)<0||bind(fd_,reinterpret_cast<struct sockaddr*>(&a),sizeof a)<0){close(fd_);fd_=-1;return false;}return true;
    }
public:
    // Call on visibility/focus/PDC/reverse events; no launches, writes or disk I/O in handlers.
    void context(bool visible,bool focused,bool verified_park,bool verified_drive,bool blocked,uint64_t now){
        bool was=state.visible&&state.focused&&(state.parked||state.drive_view)&&!state.blocked;
        bool changed=state.parked!=verified_park || state.drive_view!=(verified_drive&&!verified_park);
        me_context_mode(&state,visible,focused,verified_park,verified_drive,blocked,now);
        if(monitor_){
            if(!visible||!focused||blocked)stop();
        }else if(was&&(changed||!visible||!focused||(!verified_park&&!verified_drive)||blocked))stop();
    }
    // Call only after explicit settings confirmation, from tick. No writes for unchanged settings.
    bool save(){unsigned char d[ME_PREF_BYTES];if(!me_encode_prefs(&state.prefs,d))return false;if(saved_valid_&&!memcmp(d,saved_,sizeof d))return true;if(!saveSmallFile(prefs_path_,d,sizeof d))return false;memcpy(saved_,d,sizeof d);saved_valid_=true;return true;}
    bool wantsWorker()const{
        if(monitor_)return state.visible&&state.focused&&!state.blocked;
        return state.visible&&state.focused&&(state.parked||state.drive_view)&&
               !state.blocked&&!state.locked&&(!state.prefs.ethanol_manual||!state.prefs.level_manual);
    }
    // Consume the latest frame and any worker exit before applying a queued lock.
    void receive(uint64_t now){
        if(child_<=0)return;
        reap_worker(child_);
        if(child_<=0){
            closePark();
            const bool failed=wantsWorker()&&!stopping_;
            retry_=backoff_.ended(now,2000,failed);
            if(failed){
                if(!state.prefs.ethanol_manual)state.active_confirmed=0;
                if(!state.prefs.level_manual&&!state.confirmed_idrive)state.tank_confirmed=0;
            }
            stopping_=false;
            me_invalidate_live(&state);
        }
        else if(!stopping_&&wantsWorker())drain(now);
    }
    void tick(uint64_t now){
        const bool wanted=wantsWorker();
        unsigned selected=0;
        if(!state.prefs.ethanol_manual)selected|=1u<<BD_ETHANOL;
        if(!state.prefs.level_manual)selected|=1u<<BD_FUEL_LEVEL;
        // Keep one worker and one lease through manual/locked transitions.
        if(monitor_)selected=(1u<<BD_ETHANOL)|(1u<<BD_FUEL_LEVEL);
        if(!wanted){stop();return;}
        if(child_>0&&mask_!=selected){stop();return;}
        if(child_<=0&&now>=retry_&&now>=state.opened&&now-state.opened>=1500){
            // The previous session may still own the port. Never reload preferences on retry.
            if(fd_<0&&!openReceiver()){
                backoff_.launched(now);
                retry_=backoff_.ended(now,2000,true);
                return;
            }
            // Flush old frames before starting a new collector session. Bounded; timestamp gate remains active.
            char b[BD_MAX_PACKET+1];for(unsigned i=0;i<16;i++)if(recv(fd_,b,sizeof b,0)<=0)break;
            me_invalidate_live(&state);state.opened=now;
            char host[16], mask[16], port[8];
            snprintf(mask,sizeof mask,"%u",selected);snprintf(port,sizeof port,"%u",port_);
            if(installed_gateway(worker_,host)){const char *args[]={worker_,"--host",host,"--session","--signals",mask,"--udp-port",port,0};child_=monitor_?startMonitor(host,mask,port,now):launch(args,-1);if(child_>0){mask_=selected;backoff_.launched(now);}}
            retry_=now+backoff_.pause(2000);if(child_<=0){backoff_.launched(now);retry_=backoff_.ended(now,2000,true);}
        }
    }
    bool needs_reap()const{return child_>0;}
    void shutdown(){stop();if(fd_>=0){close(fd_);fd_=-1;}}
};
#endif
