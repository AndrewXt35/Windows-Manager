// ===============================
// WINDOWS MASTER - UI DEMO
// wxWidgets + WinAPI System Monitor
// ===============================

#define WIN32_LEAN_AND_MEAN

#include <winsock2.h>   
#include <windows.h>
#include <tlhelp32.h>

#include <wx/wx.h>
#include <wx/listctrl.h>
#include <wx/timer.h>
#include <wx/notebook.h>
#include <wx/textctrl.h>
#include <wx/statline.h>
#include <wx/slider.h>
#include <wx/scrolwin.h>

#include <vector>
#include <string>
#include <map>
#include <algorithm>

// ===============================
// EXTERNAL MODULES (YOU PROVIDE)
// ===============================

#include "audio_control.h"
// ===============================
// DATA STRUCTURES
// ===============================

struct ProcessInfo {
    DWORD pid;
    std::wstring name;
    double cpuUsage;
    int64_t memoryMB;
};

static bool CompareByCPU(const ProcessInfo& a, const ProcessInfo& b) {
    return a.cpuUsage > b.cpuUsage;
}

static bool CompareByMemory(const ProcessInfo& a, const ProcessInfo& b) {
    return a.memoryMB > b.memoryMB;
}

// ===============================
// PROCESS SNAPSHOT
// ===============================

std::vector<ProcessInfo> GetAllProcesses() {
    std::vector<ProcessInfo> processes;

    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return processes;

    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);

    if (Process32FirstW(snapshot, &pe)) {
        do {
            ProcessInfo p;
            p.pid = pe.th32ProcessID;
            p.name = pe.szExeFile;
            p.cpuUsage = 0;
            p.memoryMB = 0;
            processes.push_back(p);
        } while (Process32NextW(snapshot, &pe));
    }

    CloseHandle(snapshot);
    return processes;
}

// ===============================
// UI HELPERS
// ===============================

static void StyleButton(wxButton* btn) {
    btn->SetBackgroundColour(wxColour(20, 30, 50));
    btn->SetForegroundColour(wxColour(255, 255, 255));
}

// ===============================
// MAIN FRAME
// ===============================

class TaskManagerFrame : public wxFrame {
private:
    wxNotebook* notebook;
    wxListView* processList;
    wxListView* startupList;
    wxTextCtrl* searchBox;
    wxTimer* timer;
    wxStaticText* stats;

    std::vector<ProcessInfo> processes;
    wxString sortMode = "CPU";

    AudioControl audio;

public:
    TaskManagerFrame()
        : wxFrame(nullptr, wxID_ANY, "WINDOWS MASTER DEMO",
                  wxDefaultPosition, wxSize(1400, 850)) {

        SetBackgroundColour(wxColour(10, 15, 30));

        CreateStatusBar();
        SetStatusText("Ready");

        audio.Initialize();

        notebook = new wxNotebook(this, wxID_ANY);

        // ===============================
        // PROCESS TAB
        // ===============================
        wxPanel* processPanel = new wxPanel(notebook);
        processPanel->SetBackgroundColour(wxColour(10, 15, 30));

        wxBoxSizer* psizer = new wxBoxSizer(wxVERTICAL);

        searchBox = new wxTextCtrl(processPanel, wxID_ANY);
        processList = new wxListView(processPanel, wxID_ANY, wxDefaultPosition,
                                     wxDefaultSize, wxLC_REPORT);

        processList->AppendColumn("PID", wxLIST_FORMAT_RIGHT, 100);
        processList->AppendColumn("NAME", wxLIST_FORMAT_LEFT, 400);
        processList->AppendColumn("CPU", wxLIST_FORMAT_RIGHT, 100);
        processList->AppendColumn("MEM", wxLIST_FORMAT_RIGHT, 120);

        psizer->Add(searchBox, 0, wxEXPAND | wxALL, 5);
        psizer->Add(processList, 1, wxEXPAND | wxALL, 5);
        processPanel->SetSizer(psizer);

        notebook->AddPage(processPanel, "PROCESSES");

        // ===============================
        // TIMER
        // ===============================
        timer = new wxTimer(this);
        Bind(wxEVT_TIMER, &TaskManagerFrame::OnTick, this);
        timer->Start(2000);

        RefreshProcesses();
    }

    // ===============================
    // PROCESS REFRESH
    // ===============================
    void RefreshProcesses() {
        auto list = GetAllProcesses();

        wxString filter = searchBox->GetValue().Lower();

        std::vector<ProcessInfo> filtered;

        for (auto& p : list) {
            wxString name = p.name;
            name.MakeLower();

            if (filter.IsEmpty() || name.Contains(filter)) {
                filtered.push_back(p);
            }
        }

        std::sort(filtered.begin(), filtered.end(), CompareByCPU);

        processList->DeleteAllItems();

        int count = std::min((int)filtered.size(), 300);

        for (int i = 0; i < count; i++) {
            long idx = processList->InsertItem(i, "");

            processList->SetItem(idx, 0, wxString::Format("%lu", filtered[i].pid));
            processList->SetItem(idx, 1, filtered[i].name);
            processList->SetItem(idx, 2, "0.0");
            processList->SetItem(idx, 3, "0");
        }

        SetStatusText(wxString::Format("Processes: %d", count));
    }

    // ===============================
    // TIMER EVENT
    // ===============================
    void OnTick(wxTimerEvent&) {
        RefreshProcesses();
    }

    ~TaskManagerFrame() {
        if (timer) timer->Stop();
    }
};

// ===============================
// APP ENTRY
// ===============================

class MyApp : public wxApp {
public:
    bool OnInit() override {
        TaskManagerFrame* frame = new TaskManagerFrame();
        frame->Show(true);
        return true;
    }
};

wxIMPLEMENT_APP(MyApp);