#include <Windows.h>
#include <iostream>
#include <TlHelp32.h>

DWORD GetPIDFromProcessName(const wchar_t* ProcName) 
{
	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, NULL);

	PROCESSENTRY32W ProcEntry = {};
	ProcEntry.dwSize = sizeof(PROCESSENTRY32W);

	Process32FirstW(hSnapshot, &ProcEntry);
	while (wcscmp(ProcEntry.szExeFile, ProcName) != 0)
	{
		if (!Process32NextW(hSnapshot, &ProcEntry))
			break;
	}

	CloseHandle(hSnapshot);
	return ProcEntry.th32ProcessID;
}

int main() 
{
	DWORD Pid = GetPIDFromProcessName(L"ac_client.exe");

	HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, Pid);

	DWORD AmountAmmo = 1000;
	SIZE_T BytesWritten = 0;
	WriteProcessMemory(hProcess, (DWORD*)0x00883890, &AmountAmmo, sizeof(DWORD), nullptr); // 0x00883890 is the address of the ammo variable in the game's memory

	CloseHandle(hProcess);

	printf("Process ID: %i", Pid);
	return 0;
}