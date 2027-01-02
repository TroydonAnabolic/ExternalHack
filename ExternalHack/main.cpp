#include <Windows.h>
#include <iostream>
#include <vector>
#include <TlHelp32.h>

template <typename T>
T ReadMultiLevelPointer(HANDLE ProcessHandle, DWORD BaseAddress, std::vector<DWORD> Offsets)
{
	DWORD Buffer = BaseAddress;
	ReadProcessMemory(ProcessHandle, (LPCVOID)Buffer, (LPVOID)&Buffer, sizeof(DWORD), nullptr);

	for (unsigned int i = 0; i < Offsets.size() - 1; i++)
		ReadProcessMemory(ProcessHandle, (LPCVOID)(Buffer + Offsets.at(i)), (LPVOID)&Buffer, sizeof(DWORD), nullptr);
	Buffer = Buffer + Offsets.at(Offsets.size() - 1);

	return Buffer;
}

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

DWORD GetBaseAddressFromProcessPid(DWORD Pid, const wchar_t* ModName)
{
	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, Pid);
	MODULEENTRY32W ModEntry = {};
	ModEntry.dwSize = sizeof(MODULEENTRY32W);

	Module32FirstW(hSnapshot, &ModEntry);
	while (wcscmp(ModEntry.szModule, ModName) != 0)
	{
		if (!Module32NextW(hSnapshot, &ModEntry))
			break;
	}

	CloseHandle(hSnapshot);
	return (DWORD)ModEntry.modBaseAddr;
}

void ChangeBytesOfProcess(HANDLE ProcessHandle, DWORD BaseAddress, std::vector<BYTE> NewBytes)
{
	DWORD OldProtect = 0;
	if (VirtualProtectEx(ProcessHandle, (LPVOID)BaseAddress, NewBytes.size(), PAGE_EXECUTE_READWRITE, &OldProtect))
	{	
		WriteProcessMemory(ProcessHandle, (LPVOID)BaseAddress, &NewBytes.at(0), NewBytes.size(), nullptr);
		VirtualProtectEx(ProcessHandle, (LPVOID)BaseAddress, NewBytes.size(), OldProtect, &OldProtect);
	}


}

int main() 
{
	DWORD Pid = GetPIDFromProcessName(L"ac_client.exe");
	DWORD BaseAddr = GetBaseAddressFromProcessPid(Pid, L"ac_client.exe");

	HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, Pid);

	// 0x00883890 is the address of the ammo variable in the game's memory
	// DWORD AmountAmmo = 1000;
	// SIZE_T BytesWritten = 0;
	// WriteProcessMemory(hProcess, (DWORD*)0x00883890, &AmountAmmo, sizeof(DWORD), nullptr); 

	// DWORD localPlayerAddress = ReadMultiLevelPointer<DWORD>(hProcess, BaseAddr + 0x0017F110, { 0x0, 0x0 });

	ChangeBytesOfProcess(hProcess, BaseAddr + 0xC73EF , { 0xFF, 0x00 }); 

	CloseHandle(hProcess); 

	//printf("localPlayerAddress: %i", localPlayerAddress);
	return 0;
}