/*******************************************************************************
进程相关的处理
modify list:
2020/08/31 新增，拷贝自TeaMfc::ProcessHelper，
*******************************************************************************/
#pragma once

#include <string>
#include <vector>
#include <stdint.h>
#include "StrDef.h"
#ifdef WIN32
#include <windows.h>
#include <tlhelp32.h> // 声明快照函数的头文件
#elif defined(Q_OS_LINUX)
///TODO:Linux
#endif



class ProcessHelper
{
public:
	/******************************************************************************
	function: 获取进程的命令行参数，包括其它进程
	@param:
	return： 0-success
	*******************************************************************************/
#ifdef WIN32
	static std::wstring ProcessHelper::GetProcessCmdLine(uint32_t pid);
#elif defined(Q_OS_LINUX)
	///TODO:Linux
#endif

		/* function: 根据进程名字，枚举所有进程
		* author: huangyongbo  15-06-08 15:39
		* paramter:
		* return value: TEA_SUECESS, TEA_FAIL
		*/
#ifdef WIN32
	static int FindProcess(const std::string_t& strExeFile, std::vector<PROCESSENTRY32> &vec);
#elif defined(Q_OS_LINUX)
		///TODO:Linux
#endif

		/******************************************************************************
		function: check process exist
		@param:
		return： 0-process exist, 1-process not exist
		*******************************************************************************/
	static int FindProcess(uint32_t uPorcessID);

	/* function: 杀死进程
	* author: huangyongbo  15-06-08 15:28
	* paramter:
	* return value:
	*/
	static int KillProcess(uint32_t dwProcessID);

	/* function: 杀死进程
	* author: huangyongbo  15-06-08 15:28
	* strProcessName: 进程名字
	* dwExcludeProcessID: 例外的进程，如果为0，杀死所有
	* return value: 返回杀死了多少个进程
    */
    static int KillProcess(const std::string_t& strProcessName,const std::string_t &groupname, uint32_t dwExcludeProcessID);


	/* function: 提升进程的调试权限
	* author: huangyongbo  15-06-08 15:39
	* paramter:
	* return value:
	*/
#ifdef WIN32
	static int EnableDebugPrivilege(HANDLE hProcess);
#elif defined(Q_OS_LINUX)
	///TODO:Linux
#endif

		/* function: get current process id
		* author: huangyongbo  15-06-08 15:39
		* paramter:
		* return value:
		*/
	static uint64_t GetCurPid();
};

