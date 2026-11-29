#include "ProcessHelper.h"
#include <string>
#include <assert.h>

#ifdef WIN32
#include <tchar.h>
#else
#endif // WIN32
using namespace std;


#ifdef WIN32
#include <winternl.h> //GetProcessCmdLine
#include <bcrypt.h> //GetProcessCmdLine
wstring ProcessHelper::GetProcessCmdLine(uint32_t pid)
{
    //ԭ�ģ�https://blog.csdn.net/DeathMemory/article/details/50261917
        wstring strRet(L"");
    typedef NTSTATUS(WINAPI *NtQueryInformationProcessFake)(HANDLE, uint32_t, PVOID, ULONG, PULONG);
    NtQueryInformationProcessFake ntQ = nullptr;
    HANDLE hproc = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (INVALID_HANDLE_VALUE == hproc)
    {
        return strRet;
    }

    try
    {
        HANDLE hnewdup = NULL;
        PEB peb;
        RTL_USER_PROCESS_PARAMETERS upps;
        WCHAR buffer[MAX_PATH] = { NULL };
        HMODULE hm = LoadLibrary(_T("Ntdll.dll"));
        ntQ = (NtQueryInformationProcessFake)GetProcAddress(hm, "NtQueryInformationProcess");
        if (DuplicateHandle(GetCurrentProcess(), hproc, GetCurrentProcess(), &hnewdup, 0, FALSE, DUPLICATE_SAME_ACCESS))
        {
            PROCESS_BASIC_INFORMATION pbi;
            NTSTATUS isok = ntQ(hnewdup, 0/*ProcessBasicInformation*/, (PVOID)&pbi, sizeof(PROCESS_BASIC_INFORMATION), 0);
            if (BCRYPT_SUCCESS(isok))
            {
                if (ReadProcessMemory(hnewdup, pbi.PebBaseAddress, &peb, sizeof(PEB), 0))
                {
                    if (ReadProcessMemory(hnewdup, peb.ProcessParameters, &upps, sizeof(RTL_USER_PROCESS_PARAMETERS), 0))
                    {
                        WCHAR *buffer = new WCHAR[upps.CommandLine.Length + 1];
                        ZeroMemory(buffer, (upps.CommandLine.Length + 1) * sizeof(WCHAR));
                        ReadProcessMemory(hnewdup, upps.CommandLine.Buffer, buffer, upps.CommandLine.Length, 0);
                        strRet = buffer;
                        delete buffer;
                    }

                }
            }
            CloseHandle(hnewdup);
        }
    }
    catch (...)
    {
        //TEA_LOG(LOG_ERROR, _T("exception"));
    }


    CloseHandle(hproc);

    return strRet;

}


int ProcessHelper::EnableDebugPrivilege(HANDLE hProcess)
{
    HANDLE token;
    TOKEN_PRIVILEGES tp;
    //�򿪽������ƻ�
    if(!OpenProcessToken(hProcess,
                          TOKEN_ADJUST_PRIVILEGES|TOKEN_QUERY,&token))
    {
        //cout<<"open process token error!\n";
        assert(0);
        return 1;
    }
    //��ý��̱���ΨһID
    LUID luid;
    if(!LookupPrivilegeValue(NULL,SE_DEBUG_NAME,&luid))
    {
        //cout<<"lookup privilege value error!\n";
        assert(0);
        return 1;
    }
    tp.PrivilegeCount=1;
    tp.Privileges[0].Attributes=SE_PRIVILEGE_ENABLED;
    tp.Privileges[0].Luid=luid;
    //��������Ȩ��
    if(!AdjustTokenPrivileges(token,0,&tp,sizeof(TOKEN_PRIVILEGES),NULL,NULL))
    {
        //cout<<"adjust token privilege error!\n";
        assert(0);
        return 1;
    }
    return 0;
}

int ProcessHelper::FindProcess(const string_t& strExeFile, std::vector<PROCESSENTRY32> &vec)
{
    PROCESSENTRY32W tea;
    int nRet = 1;
    try
    {
        PROCESSENTRY32 pe32;
        // ��ʹ������ṹ֮ǰ�����������Ĵ�С
		pe32.dwSize = sizeof(pe32);

        // ��ϵͳ�ڵ����н�����һ������
        HANDLE hProcessSnap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hProcessSnap == INVALID_HANDLE_VALUE)
        {
            //TEA_LOG(LOG_ERROR, _T(" CreateToolhelp32Snapshot����ʧ�ܣ� \n"));
            return nRet;
        }

        // �������̿��գ�������ʾÿ�����̵���Ϣ
        BOOL bMore = ::Process32First(hProcessSnap, &pe32);
        while (bMore)
        {
            if (0 == _tcscmp(pe32.szExeFile, strExeFile.c_str()))
            {
                nRet = 0;
                PROCESSENTRY32 pe = pe32;
                vec.push_back(pe);
            }

            bMore = ::Process32Next(hProcessSnap, &pe32);
        }

        // ��Ҫ���������snapshot����
        ::CloseHandle(hProcessSnap);
        return nRet;

    }
    catch (...)
    {
        //TEA_LOG(LOG_ERROR, _T("exception"));
    }

    return nRet;

}
#elif defined(Q_OS_LINUX)
///TODO:Linux
#endif

uint64_t ProcessHelper::GetCurPid()
{
#ifdef I_OS_WIN
    return  ::GetCurrentProcessId();
#else
    return  0;
#endif
}

int ProcessHelper::FindProcess(uint32_t uPorcessID)
{
    int nRet = 1;
#ifdef WIN32
    try
    {
        PROCESSENTRY32 pe32;
        // ��ʹ������ṹ֮ǰ�����������Ĵ�С
		pe32.dwSize = sizeof(pe32);

        // ��ϵͳ�ڵ����н�����һ������
        HANDLE hProcessSnap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hProcessSnap == INVALID_HANDLE_VALUE)
        {
            //TEA_LOG(LOG_ERROR, _T(" CreateToolhelp32Snapshot����ʧ�ܣ� \n"));
            return nRet;
        }

        // �������̿��գ�������ʾÿ�����̵���Ϣ
        BOOL bMore = ::Process32First(hProcessSnap, &pe32);
        while (bMore)
        {
            if (pe32.th32ProcessID == uPorcessID)
            {
                nRet = 0;
                break;
            }

            bMore = ::Process32Next(hProcessSnap, &pe32);
        }

        // ��Ҫ���������snapshot����
        ::CloseHandle(hProcessSnap);
        return nRet;

    }
    catch (...)
    {
        //TEA_LOG(LOG_ERROR, _T("exception"));
    }
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif

    return nRet;
}

int ProcessHelper::KillProcess(uint32_t dwProcessID)
{
#ifdef WIN32
    // When the all operation fail this function terminate the "winlogon" Process for force exit the system.  
    HANDLE hYourTargetProcess = ::OpenProcess(PROCESS_TERMINATE,FALSE,dwProcessID); 
    if(hYourTargetProcess == NULL)  
    {  
        return 1;  
    } 

    return (TRUE == TerminateProcess(hYourTargetProcess, 0))?0:1;
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif
    return 0;
}

#ifdef WIN32
// 获取进程的命令行信息
std::string_t GetProcessCommandLine(DWORD processID)
{
    std::string_t commandLine;
    HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, processID);
    if (hProcess == NULL) {
        return commandLine; // 无法打开进程
    }

    // 使用 NtQueryInformationProcess 获取命令行
    typedef NTSTATUS(NTAPI *pNtQueryInformationProcess)(
        HANDLE ProcessHandle,
        PROCESSINFOCLASS ProcessInformationClass,
        PVOID ProcessInformation,
        ULONG ProcessInformationLength,
        PULONG ReturnLength
        );

    HMODULE hNtDll = GetModuleHandle(L"ntdll.dll");
    if (hNtDll == NULL) {
        CloseHandle(hProcess);
        return commandLine;
    }

    pNtQueryInformationProcess NtQueryInformationProcess =
        (pNtQueryInformationProcess)GetProcAddress(hNtDll, "NtQueryInformationProcess");
    if (NtQueryInformationProcess == NULL) {
        CloseHandle(hProcess);
        return commandLine;
    }

    PROCESS_BASIC_INFORMATION pbi;
    NTSTATUS status = NtQueryInformationProcess(hProcess, ProcessBasicInformation, &pbi, sizeof(pbi), NULL);
    if (status != 0) {
        CloseHandle(hProcess);
        return commandLine;
    }

    PEB peb;
    if (!ReadProcessMemory(hProcess, pbi.PebBaseAddress, &peb, sizeof(peb), NULL)) {
        CloseHandle(hProcess);
        return commandLine;
    }

    RTL_USER_PROCESS_PARAMETERS upp;
    if (!ReadProcessMemory(hProcess, peb.ProcessParameters, &upp, sizeof(upp), NULL)) {
        CloseHandle(hProcess);
        return commandLine;
    }

    WCHAR *buffer = new WCHAR[upp.CommandLine.Length + 1];
    if (!ReadProcessMemory(hProcess, upp.CommandLine.Buffer, buffer, upp.CommandLine.Length, NULL)) {
        delete[] buffer;
        CloseHandle(hProcess);
        return commandLine;
    }

    buffer[upp.CommandLine.Length / sizeof(CHAR)] = L'\0';
    commandLine = buffer;
    delete[] buffer;

    CloseHandle(hProcess);
    return commandLine;
}

#endif
#include <iostream>
int ProcessHelper::KillProcess(const string_t& strProcessName,const std::string_t &groupname, uint32_t dwExcludeProcessID)
{
    int nRet = 0;
#ifdef WIN32
    try
    {
        PROCESSENTRY32 pe32;
        // ��ʹ������ṹ֮ǰ�����������Ĵ�С
		pe32.dwSize = sizeof(pe32);

        // ��ϵͳ�ڵ����н�����һ������
        HANDLE hProcessSnap = ::CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hProcessSnap == INVALID_HANDLE_VALUE)
        {
            //TEA_LOG(LOG_ERROR, _T(" CreateToolhelp32Snapshot����ʧ�ܣ� \n"));
            return -1;
        }

        // �������̿��գ�������ʾÿ�����̵���Ϣ
        BOOL bMore = ::Process32First(hProcessSnap, &pe32);
        while (bMore)
        {
            if (0 == _tcscmp(pe32.szExeFile, strProcessName.c_str()))
            {
                bool bKill = true;
                if(!groupname.empty())
                {
                    std::string_t commandLine = GetProcessCommandLine(pe32.th32ProcessID);
                    // 检查命令行是否包含指定字符 不包含
                    if (!commandLine.empty())
                    {
                        if((wcsstr(commandLine.c_str(), groupname.c_str()) == nullptr))
                        {
                            std::wcout << "PID: " << pe32.th32ProcessID << ", Command Line: " << commandLine << std::endl;
                            bKill = false;
                        }
                    }
//                    else
//                    {
//                        bKill = false;
//                    }
                }
                if(bKill)
                {
                    // 				PROCESSENTRY32 pe = pe32;

                    // 				vec.push_back(pe);
                    if (0 == dwExcludeProcessID)
                    {
                        if (0 != KillProcess(pe32.th32ProcessID))
                        {
                            //LogErr(_T("kill process failed. %s"), strProcessName.c_str());
                        }
                        else
                        {
                            //LogInfo(_T("kill process success. %s"), strProcessName.c_str());
                        }
                        ++nRet;
                    }
                    else if (dwExcludeProcessID != pe32.th32ProcessID)
                    {
                        if (0 != KillProcess(pe32.th32ProcessID))
                        {
                            //LogErr(_T("kill process failed. %s"), strProcessName.c_str());
                        }
                        else
                        {
                            //LogInfo(_T("kill process success. %s"), strProcessName.c_str());
                        }
                        ++nRet;
                    }
                }
            }

            bMore = ::Process32Next(hProcessSnap, &pe32);
        }

        // ��Ҫ���������snapshot����
        ::CloseHandle(hProcessSnap);
        return nRet;
    }
    catch (...)
    {
        //TEA_LOG(LOG_ERROR, _T("exception"));
    }
#elif defined(Q_OS_LINUX)
    ///TODO:Linux
#endif
    return 0;
}

