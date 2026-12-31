// Link the session with this in-memory socket instead of the UDP transport.
#include "Native/Bridge.h"
#include "DogcomSocket.h"
#include "Native/Core/Reasons.h"
#include <cassert>
#include <cstdio>
#include <string>
#include <atomic>
#include <thread>
#include <chrono>

static std::atomic<int> reads{0};
static std::atomic<bool> loggedIn{false};
static bool reject = false;
DogcomSocket::DogcomSocket() {}
DogcomSocket::~DogcomSocket() {}
void DogcomSocket::init() {}
const char *DogcomSocketException::what() const noexcept { return "test"; }
int DogcomSocket::write(const char *buf, int len) {
    assert(len>0 && buf);
    return len;
}
int DogcomSocket::read(char *buf) {
    memset(buf,0,64);
    switch (++reads) {
    case 1: buf[0]=2; buf[20]=10; buf[23]=7; break;
    case 2:
        if (reject) { buf[0]=5; buf[4]=LOGIN_WRONG_PASS; }
        else buf[0]=4;
        break;
    default: buf[0]=7; buf[2]=0x28; break;
    }
    return 64;
}
void online(void *,const char *ip) {
    assert(std::string(ip)=="10.0.0.7");
    loggedIn=true;
}
int main() {
    auto mac="02:00:00:00:00:01";
    assert(!campusCreate("demo","invalid","xx"));
    assert(!campusCreate("demo","12345678901234567",mac));
    for (int length : {1,8,9,15,16}) {
        reads=0;
        loggedIn=false;
        auto *s=campusCreate("demo",std::string(length,'x').c_str(),mac);
        assert(s);
        std::thread cancel([=] {
            for(int i=0; i<200 && reads<7; ++i) std::this_thread::sleep_for(std::chrono::milliseconds(10));
            campusStop(s);
        });
        assert(campusRun(s,nullptr,online)==OFF_USER_LOGOUT);
        cancel.join();
        assert(loggedIn && reads==7);
        campusFree(s);
    }
    reject=true;
    reads=0;
    loggedIn=false;
    auto *s=campusCreate("demo","sample",mac);
    assert(campusRun(s,nullptr,online)==OFF_WRONG_PASS && !loggedIn);
    campusFree(s);
    puts("PASS · mock login, heartbeat, cancellation and rejection");
}
