#ifndef AUDIO_CONTROL_H
#define AUDIO_CONTROL_H

#include <windows.h>
#include <psapi.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <audiopolicy.h>
#include <vector>
#include <string>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "psapi.lib")

struct AudioApp {
    DWORD pid;
    std::wstring name;
    float volume;
    bool muted;
};

class AudioControl {
private:
    IMMDeviceEnumerator* pEnumerator;
    IMMDevice* pDevice;
    IAudioSessionManager2* pSessionManager;
    
    std::wstring GetProcessName(DWORD pid) {
        std::wstring name = L"Unknown";
        HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid);
        if (hProcess) {
            wchar_t path[MAX_PATH];
            if (GetModuleFileNameExW(hProcess, NULL, path, MAX_PATH)) {
                name = path;
                size_t pos = name.find_last_of(L"\\");
                if (pos != std::wstring::npos) {
                    name = name.substr(pos + 1);
                }
            }
            CloseHandle(hProcess);
        }
        return name;
    }
    
public:
    AudioControl() : pEnumerator(nullptr), pDevice(nullptr), pSessionManager(nullptr) {
        CoInitializeEx(NULL, COINIT_MULTITHREADED);
    }
    
    ~AudioControl() {
        if (pSessionManager) pSessionManager->Release();
        if (pDevice) pDevice->Release();
        if (pEnumerator) pEnumerator->Release();
        CoUninitialize();
    }
    
    bool Initialize() {
        HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL,
                                       __uuidof(IMMDeviceEnumerator), (void**)&pEnumerator);
        if (FAILED(hr)) return false;
        
        hr = pEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &pDevice);
        if (FAILED(hr)) return false;
        
        hr = pDevice->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, NULL,
                                (void**)&pSessionManager);
        if (FAILED(hr)) return false;
        
        return true;
    }
    
    std::vector<AudioApp> GetAudioSessions() {
        std::vector<AudioApp> apps;
        
        if (!pSessionManager) return apps;
        
        IAudioSessionEnumerator* pSessionEnumerator = nullptr;
        HRESULT hr = pSessionManager->GetSessionEnumerator(&pSessionEnumerator);
        if (FAILED(hr)) return apps;
        
        int count = 0;
        pSessionEnumerator->GetCount(&count);
        
        for (int i = 0; i < count; i++) {
            IAudioSessionControl* pSessionControl = nullptr;
            hr = pSessionEnumerator->GetSession(i, &pSessionControl);
            if (FAILED(hr)) continue;
            
            IAudioSessionControl2* pSessionControl2 = nullptr;
            hr = pSessionControl->QueryInterface(__uuidof(IAudioSessionControl2), 
                                                  (void**)&pSessionControl2);
            if (FAILED(hr)) {
                pSessionControl->Release();
                continue;
            }
            
            ISimpleAudioVolume* pVolume = nullptr;
            hr = pSessionControl->QueryInterface(__uuidof(ISimpleAudioVolume), 
                                                  (void**)&pVolume);
            if (SUCCEEDED(hr)) {
                AudioApp app;
                
                DWORD pid = 0;
                pSessionControl2->GetProcessId(&pid);
                app.pid = pid;
                
                if (pid != 0) {
                    app.name = GetProcessName(pid);
                } else {
                    app.name = L"System Sounds";
                }
                
                pVolume->GetMasterVolume(&app.volume);
                BOOL muted;
                pVolume->GetMute(&muted);
                app.muted = (muted == TRUE);
                
                apps.push_back(app);
                pVolume->Release();
            }
            
            pSessionControl2->Release();
            pSessionControl->Release();
        }
        
        pSessionEnumerator->Release();
        return apps;
    }
    
    bool SetVolume(DWORD pid, float volume) {
        if (!pSessionManager) return false;
        
        IAudioSessionEnumerator* pSessionEnumerator = nullptr;
        HRESULT hr = pSessionManager->GetSessionEnumerator(&pSessionEnumerator);
        if (FAILED(hr)) return false;
        
        int count = 0;
        pSessionEnumerator->GetCount(&count);
        bool found = false;
        
        for (int i = 0; i < count; i++) {
            IAudioSessionControl* pSessionControl = nullptr;
            hr = pSessionEnumerator->GetSession(i, &pSessionControl);
            if (FAILED(hr)) continue;
            
            IAudioSessionControl2* pSessionControl2 = nullptr;
            hr = pSessionControl->QueryInterface(__uuidof(IAudioSessionControl2), 
                                                  (void**)&pSessionControl2);
            if (FAILED(hr)) {
                pSessionControl->Release();
                continue;
            }
            
            DWORD sessionPid = 0;
            pSessionControl2->GetProcessId(&sessionPid);
            
            if (sessionPid == pid) {
                ISimpleAudioVolume* pVolume = nullptr;
                hr = pSessionControl->QueryInterface(__uuidof(ISimpleAudioVolume), 
                                                      (void**)&pVolume);
                if (SUCCEEDED(hr)) {
                    // Clamp volume between 0 and 1
                    if (volume < 0) volume = 0;
                    if (volume > 1) volume = 1;
                    pVolume->SetMasterVolume(volume, NULL);
                    pVolume->Release();
                    found = true;
                }
                pSessionControl2->Release();
                pSessionControl->Release();
                break;
            }
            
            pSessionControl2->Release();
            pSessionControl->Release();
        }
        
        pSessionEnumerator->Release();
        return found;
    }
    
    bool SetMute(DWORD pid, bool mute) {
        if (!pSessionManager) return false;
        
        IAudioSessionEnumerator* pSessionEnumerator = nullptr;
        HRESULT hr = pSessionManager->GetSessionEnumerator(&pSessionEnumerator);
        if (FAILED(hr)) return false;
        
        int count = 0;
        pSessionEnumerator->GetCount(&count);
        bool found = false;
        
        for (int i = 0; i < count; i++) {
            IAudioSessionControl* pSessionControl = nullptr;
            hr = pSessionEnumerator->GetSession(i, &pSessionControl);
            if (FAILED(hr)) continue;
            
            IAudioSessionControl2* pSessionControl2 = nullptr;
            hr = pSessionControl->QueryInterface(__uuidof(IAudioSessionControl2), 
                                                  (void**)&pSessionControl2);
            if (FAILED(hr)) {
                pSessionControl->Release();
                continue;
            }
            
            DWORD sessionPid = 0;
            pSessionControl2->GetProcessId(&sessionPid);
            
            if (sessionPid == pid) {
                ISimpleAudioVolume* pVolume = nullptr;
                hr = pSessionControl->QueryInterface(__uuidof(ISimpleAudioVolume), 
                                                      (void**)&pVolume);
                if (SUCCEEDED(hr)) {
                    pVolume->SetMute(mute ? TRUE : FALSE, NULL);
                    pVolume->Release();
                    found = true;
                }
                pSessionControl2->Release();
                pSessionControl->Release();
                break;
            }
            
            pSessionControl2->Release();
            pSessionControl->Release();
        }
        
        pSessionEnumerator->Release();
        return found;
    }
};

#endif