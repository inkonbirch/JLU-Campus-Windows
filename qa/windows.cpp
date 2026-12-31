// Isolated tests for this client's window on a fresh Windows runner.
// Does not enter credentials, start authentication or contact a network.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <stdexcept>
#include <string>
static HWND window=nullptr,userBox=nullptr,passwordBox=nullptr;
static int dpi=96;
static int failures=0;
void check(bool ok,const char *what){
    printf("%s %s\n",ok?"PASS":"FAIL",what);
    fflush(stdout);
    if(!ok)++failures;
}
void require(bool ok,const char *what){if(!ok)throw std::runtime_error(what);}
DWORD_PTR send(HWND target,UINT message,WPARAM w=0,LPARAM l=0){
    DWORD_PTR result=0;
    require(SendMessageTimeoutW(target,message,w,l,SMTO_ABORTIFHUNG|SMTO_BLOCK,3500,&result)!=0,"window did not respond");
    return result;
}
int px(int units){return MulDiv(units,dpi,96);}
void click(int x,int y){
    Sleep(170);
    const auto packed=MAKELPARAM(px(x),px(y));
    send(window,WM_LBUTTONDOWN,MK_LBUTTON,packed);
    send(window,WM_LBUTTONUP,0,packed);
    Sleep(170);
}
bool visible(){return IsWindowVisible(userBox)&&IsWindowVisible(passwordBox);}
bool hidden(){return !IsWindowVisible(userBox)&&!IsWindowVisible(passwordBox);}
bool saved(const wchar_t *key,DWORD expected){
    DWORD value=0,bytes=sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER,L"Software\\JLU Campus\\Windows",key,RRF_RT_REG_DWORD,nullptr,&value,&bytes)==ERROR_SUCCESS&&value==expected;
}
PROCESS_INFORMATION launch(){
    STARTUPINFOW info{}; info.cb=sizeof(info);
    PROCESS_INFORMATION pi{};
    wchar_t cmd[]=L"\".\\qa\\JLU Campus.exe\"";
    require(CreateProcessW(L".\\qa\\JLU Campus.exe",cmd,nullptr,nullptr,FALSE,0,nullptr,nullptr,&info,&pi)!=FALSE,"could not launch client");
    CloseHandle(pi.hThread);
    return pi;
}
int main(){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    PROCESS_INFORMATION pi{};
    try{
        pi=launch();
        WaitForInputIdle(pi.hProcess,10000);
        for(int i=0;i<100;i++){
            window=FindWindowW(L"JLUCAMPUS.PrivateWindow.2",L"JLU Campus");
            DWORD pid=0;
            if(window&&GetWindowThreadProcessId(window,&pid)&&pid==pi.dwProcessId&&IsWindowVisible(window))break;
            window=nullptr;
            if(WaitForSingleObject(pi.hProcess,100)==WAIT_OBJECT_0)break;
        }
        require(window!=nullptr,"no visible JLU Campus window");
        check(true,"real client process and visible window");
        dpi=GetDpiForWindow(window);
        RECT rect{}; GetClientRect(window,&rect);
        printf("DPI %d, client size %ld by %ld\n",dpi,rect.right,rect.bottom);
        check(dpi>0&&rect.right==px(348)&&rect.bottom==px(452),"logical 348 x 452 panel");
        userBox=GetDlgItem(window,501);passwordBox=GetDlgItem(window,502);
        require(userBox&&passwordBox&&visible(),"login controls are missing");
        check(true,"both login fields visible");
        check(send(passwordBox,EM_GETPASSWORDCHAR)!=0,"initial password masking");
        click(310,238);
        check(send(passwordBox,EM_GETPASSWORDCHAR)==0,"show password toggle, empty input");
        click(310,238);
        check(send(passwordBox,EM_GETPASSWORDCHAR)!=0,"restore password masking");
        click(276,25);
        check(hidden(),"gear opens settings");
        click(301,109);check(saved(L"Keep",1),"keep switch on");
        click(301,109);check(saved(L"Keep",0),"keep switch off");
        click(301,70);check(saved(L"Resume",0),"wake preference off");
        click(301,70);check(saved(L"Resume",1),"wake preference on");
        click(47,427);click(28,25);
        check(hidden(),"About and back to settings");
        click(28,25);check(visible(),"settings back to login");
        click(300,278);check(hidden(),"adapter page");
        click(28,25);check(visible(),"back from adapters");
        click(60,427);check(hidden(),"help page");
        click(28,25);check(visible(),"back from help");
        for(int i=0;i<3;i++){click(276,25);click(28,25);}
        RECT again{};GetClientRect(window,&again);
        check(visible()&&EqualRect(&rect,&again),"three round trips without panel resizing");
        auto second=launch();
        bool one=WaitForSingleObject(second.hProcess,5000)==WAIT_OBJECT_0;
        check(one&&IsWindow(window)&&IsWindowVisible(window),"second launch reuses first instance");
        CloseHandle(second.hProcess);
        if(FindWindowW(L"Shell_TrayWnd",nullptr)){
            PostMessageW(window,WM_CLOSE,0,0);Sleep(600);
            check(IsWindow(window)&&!IsWindowVisible(window),"close to tray with Explorer");
            if(IsWindow(window)&&!IsWindowVisible(window)){
                auto third=launch();WaitForSingleObject(third.hProcess,5000);CloseHandle(third.hProcess);
                Sleep(360);check(IsWindowVisible(window),"reopen from second launch");
            }
        }else puts("SKIP no Explorer desktop in runner, tray not exercised");
        require(PostMessageW(window,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(px(302),px(427)))!=FALSE,"exit control unavailable");
        PostMessageW(window,WM_LBUTTONUP,0,MAKELPARAM(px(302),px(427)));
        DWORD code=STILL_ACTIVE;
        bool done=WaitForSingleObject(pi.hProcess,5000)==WAIT_OBJECT_0;
        GetExitCodeProcess(pi.hProcess,&code);
        check(done&&code==0,"clean Exit via panel");
    }catch(const std::exception &err){
        printf("FAIL %s (Win32 %lu)\n",err.what(),GetLastError());++failures;
    }
    if(pi.hProcess){
        DWORD code=0;GetExitCodeProcess(pi.hProcess,&code);
        printf("Process status 0x%08lX, failures %d\n",code,failures);CloseHandle(pi.hProcess);
    }
    return failures?1:0;
}
