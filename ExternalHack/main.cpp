#include <Windows.h>
#include <iostream>
#include <TlHelp32.h>

DWORD GetPIDFromProcessName(const wchar_t* ProcName) 
{
	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, NULL);
}

int main() 
{
	//DWORD processId = 0;
	//HWND hwnd = FindWindowA(NULL, "Target Window Title"); // Replace with the actual window title
	//if (hwnd) {
	//	GetWindowThreadProcessId(hwnd, &processId);
	//	std::cout << "Process ID: " << processId << std::endl;
	//}
	//else {
	//	std::cout << "Window not found!" << std::endl;
	//}
	//return 0;
	DWORD Pid = GetPIDFromProcessName(L"ac_client.exe");
	printf("Hello, World!\n");
	return 0;
}