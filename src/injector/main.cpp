// Injects gameserver.dll into the running OT6.5 client.
// Only targets FortniteClient-Win64-Shipping.exe running from the OT6.5 build folder, and only 32-bit processes,
// so it can never touch the current (live) Fortnite.
#include <windows.h>
#include <tlhelp32.h>
#include <algorithm>
#include <cstdio>
#include <cstdarg>
#include <cwctype>
#include <string>
#include <vector>

static const wchar_t* kProcessName = L"FortniteClient-Win64-Shipping.exe";
static const wchar_t* kRequiredPathPart = L"\\Fortnite (2252016-3240987)\\";

static FILE* g_log = nullptr;

static void Log(const wchar_t* fmt, ...) {
    SYSTEMTIME now{};
    GetLocalTime(&now);
    fwprintf(stdout, L"[%04u-%02u-%02u %02u:%02u:%02u.%03u] ", now.wYear, now.wMonth, now.wDay,
             now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
    va_list args;
    va_start(args, fmt);
    vfwprintf(stdout, fmt, args);
    va_end(args);
    if (g_log) {
        fwprintf(g_log, L"[%04u-%02u-%02u %02u:%02u:%02u.%03u] ", now.wYear, now.wMonth, now.wDay,
                 now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
        va_start(args, fmt);
        vfwprintf(g_log, fmt, args);
        va_end(args);
        fflush(g_log);
    }
}

static std::wstring ProcessImagePath(HANDLE process) {
    wchar_t path[MAX_PATH * 2];
    DWORD size = ARRAYSIZE(path);
    if (!QueryFullProcessImageNameW(process, 0, path, &size)) return L"";
    return std::wstring(path, size);
}

static std::vector<DWORD> FindCandidates() {
    std::vector<DWORD> pids;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return pids;
    PROCESSENTRY32W entry{ sizeof(entry) };
    for (BOOL ok = Process32FirstW(snap, &entry); ok; ok = Process32NextW(snap, &entry)) {
        if (_wcsicmp(entry.szExeFile, kProcessName) == 0) pids.push_back(entry.th32ProcessID);
    }
    CloseHandle(snap);
    return pids;
}

static bool Inject(DWORD pid, const std::wstring& dllPath) {
    HANDLE process = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION |
                                 PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid);
    if (!process) { Log(L"  OpenProcess failed (%lu)\n", GetLastError()); return false; }

    Log(L"checking candidate pid %lu\n", pid);
    std::wstring image = ProcessImagePath(process);
    Log(L"candidate executable: %s\n", image.empty() ? L"<unavailable>" : image.c_str());
    BOOL wow64 = FALSE;
    IsWow64Process(process, &wow64);
    if (image.find(kRequiredPathPart) == std::wstring::npos || !wow64) {
        Log(L"  skipping pid %lu (not the 32-bit OT6.5 client): %s\n", pid, image.c_str());
        CloseHandle(process);
        return false;
    }

    Log(L"existing target checks passed for pid %lu; starting the configured DLL load operation\n", pid);
    size_t bytes = (dllPath.size() + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote || !WriteProcessMemory(process, remote, dllPath.c_str(), bytes, nullptr)) {
        Log(L"  writing DLL path failed (%lu)\n", GetLastError());
        CloseHandle(process);
        return false;
    }

    // This injector is built 32-bit, so its kernel32!LoadLibraryW address is valid in the 32-bit target too.
    auto loadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
    HANDLE thread = CreateRemoteThread(process, nullptr, 0, loadLibrary, remote, 0, nullptr);
    if (!thread) {
        Log(L"  CreateRemoteThread failed (%lu)\n", GetLastError());
        VirtualFreeEx(process, remote, 0, MEM_RELEASE);
        CloseHandle(process);
        return false;
    }

    WaitForSingleObject(thread, 15000);
    DWORD moduleBase = 0;
    GetExitCodeThread(thread, &moduleBase);
    CloseHandle(thread);
    VirtualFreeEx(process, remote, 0, MEM_RELEASE);
    CloseHandle(process);

    if (!moduleBase) { Log(L"  LoadLibraryW returned NULL (DLL failed to load)\n"); return false; }
    Log(L"  injected into pid %lu, module at 0x%08lX\n", pid, moduleBase);
    return true;
}

int wmain(int argc, wchar_t** argv) {
    wchar_t self[MAX_PATH];
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    std::wstring logPath = self;
    logPath = logPath.substr(0, logPath.find_last_of(L'\\') + 1) + L"injector.log";
    g_log = _wfopen(logPath.c_str(), L"a");
    Log(L"=== injector session started; pid %lu ===\n", GetCurrentProcessId());
    Log(L"injector path: %s\n", self);
    Log(L"log path: %s\n", logPath.c_str());
    std::wstring dll = self;
    dll = dll.substr(0, dll.find_last_of(L'\\') + 1) + L"gameserver.dll";
    DWORD onlyPid = 0;  // --pid <n>: just that process (co-op tests run several copies)
    DWORD waitSeconds = 0;  // --wait [s]: for a copy of the game that starts after this (60 s by default)
    for (int i = 1; i < argc; i++) {
        if (wcscmp(argv[i], L"--pid") == 0 && i + 1 < argc) onlyPid = wcstoul(argv[++i], nullptr, 10);
        else if (wcscmp(argv[i], L"--wait") == 0) waitSeconds = i + 1 < argc && iswdigit(argv[i + 1][0]) ? wcstoul(argv[++i], nullptr, 10) : 60;
        else dll = argv[i];
    }

    Log(L"configured DLL path: %s\n", dll.c_str());
    if (GetFileAttributesW(dll.c_str()) == INVALID_FILE_ATTRIBUTES) {
        Log(L"DLL not found: %s\n", dll.c_str());
        return 1;
    }

    // --wait: FortniteLauncher may create the client before this injector gets scheduled.
    // Do not take a "before" snapshot: that can accidentally classify an already-running OT6.5
    // client as old and wait forever for a second copy that will never launch.
    if (waitSeconds && !onlyPid) {
        Log(L"Waiting for %s...\n", kProcessName);
        for (DWORD waited = 0; !onlyPid && waited < waitSeconds * 1000; waited += 250) {
            const std::vector<DWORD> candidates = FindCandidates();
            for (DWORD pid : candidates) {
                HANDLE process = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_QUERY_LIMITED_INFORMATION,
                                             FALSE, pid);
                if (!process) continue;
                std::wstring image = ProcessImagePath(process);
                BOOL wow64 = FALSE;
                IsWow64Process(process, &wow64);
                CloseHandle(process);
                Log(L"observed candidate pid %lu: %s\n", pid,
                    image.empty() ? L"<path unavailable>" : image.c_str());
                if (image.find(kRequiredPathPart) != std::wstring::npos && wow64) {
                    onlyPid = pid;
                    break;
                }
            }
            if (!onlyPid) Sleep(250);
        }
        if (!onlyPid) {
            Log(L"No 32-bit OT6.5 client at the expected build path appeared within %lu s.\n", waitSeconds);
            return 1;
        }
        Sleep(1000);
    }

    std::vector<DWORD> pids = FindCandidates();
    if (pids.empty()) { Log(L"No %s running.\n", kProcessName); if (g_log) fclose(g_log); return 1; }

    int injected = 0;
    for (DWORD pid : pids) {
        if (onlyPid && pid != onlyPid) continue;
        Log(L"Found %s (pid %lu)\n", kProcessName, pid);
        if (Inject(pid, dll)) injected++;
    }
    Log(L"session finished: %d successful DLL load(s) out of %zu candidate(s)\n", injected, pids.size());
    if (g_log) { fflush(g_log); fclose(g_log); g_log = nullptr; }
    return injected > 0 ? 0 : 1;
}
