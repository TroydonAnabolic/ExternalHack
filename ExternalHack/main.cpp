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

MODULEENTRY32W GetBaseAddressFromProcessPid(DWORD Pid, const wchar_t* ModName)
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

	return ModEntry;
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

void NopBytesOfProcess(HANDLE ProcessHandle, DWORD BaseAddress, SIZE_T Length)
{
	std::vector<BYTE> NopBytes(Length, 0x90);
	ChangeBytesOfProcess(ProcessHandle, BaseAddress, NopBytes);
}

DWORD FindSignature(HANDLE ProcessHandle, DWORD BaseAddress, DWORD Size, std::vector<BYTE> Signature)
{
	DWORD OldProtect = 0;
	BYTE Buffer = 0;

	for (unsigned int i = 0; i < Size; i++)
	{
		for (unsigned int j = 0; j < Signature.size(); j++)
		{
			VirtualProtectEx(ProcessHandle, (LPVOID)(BaseAddress + i + j), sizeof(BYTE), PAGE_EXECUTE_READWRITE, &OldProtect);
			ReadProcessMemory(ProcessHandle, (LPCVOID)(BaseAddress + i + j), &Buffer, sizeof(BYTE), nullptr);
			VirtualProtectEx(ProcessHandle, (LPVOID)(BaseAddress + i + j), sizeof(BYTE), OldProtect, &OldProtect);

			if (Buffer == Signature[j] || Signature[j] == 0x00)
			{
				if (j == Signature.size() - 1)
				{
					return BaseAddress + i;
				}
				continue;
			}
			break;
		}
	}
	
	return 0;
}

int main() 
{
	DWORD Pid = GetPIDFromProcessName(L"ac_client.exe");
	MODULEENTRY32W BaseMod = GetBaseAddressFromProcessPid(Pid, L"ac_client.exe");

	HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, Pid);

	// 0x00883890 is the address of the ammo variable in the game's memory, WriteProcessMemory increase the ammo to 1000
	// DWORD AmountAmmo = 1000;
	// SIZE_T BytesWritten = 0;
	// WriteProcessMemory(hProcess, (DWORD*)0x00883890, &AmountAmmo, sizeof(DWORD), nullptr); 

	// DWORD localPlayerAddress = ReadMultiLevelPointer<DWORD>(hProcess, BaseAddr + 0x0017F110, { 0x0, 0x0 });

	// Increase Ammo per shot
	// ChangeBytesOfProcess(hProcess, BaseAddr + 0xC73EF , { 0xFF, 0x00 }); 
	// ChangeBytesOfProcess(hProcess, (DWORD)BaseMod.modBaseAddr + 0xC73EF, { 0xFF, 0x00 });

	//DWORD AmmoDecrementAddress = FindSignature(hProcess, (DWORD)BaseMod.modBaseAddr, BaseMod.modBaseSize, { 0xFF, 0x08, 0x8D, 0x44 });

	// Infinite Ammo
	NopBytesOfProcess(hProcess, (DWORD)BaseMod.modBaseAddr + 0xC73EF, 2);

	CloseHandle(hProcess); 

	//printf("localPlayerAddress: %i", localPlayerAddress);
	return 0;
}