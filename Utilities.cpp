#include "stdafx.h"
#include "Utilities.h"

std::uint32_t ResolveImport(const char* importName, std::int32_t index)
{
	HMODULE hMod = GetModuleHandle(importName);
	return hMod ? (std::uint32_t)GetProcAddress(hMod, (LPCSTR)index) : NULL;
}

XNotifyQueueUI_t XNotifyQueueUI = XNotifyQueueUI_t(ResolveImport("xam.xex", 0x290));
XamGetCurrentTitleId_t XamGetCurrentTitleId = XamGetCurrentTitleId_t(ResolveImport("xam.xex", 0x1CF));
void XNotify(const char* text, XNOTIFYQUEUEUI_TYPE icon)
{
	XNotifyQueueUI(icon, 0xFF, XNOTIFY_SYSTEM, ConvertToWChar(text), 0);
}

wchar_t* ConvertToWChar(const char* text)
{
	const size_t cSize = strlen(text) + 1;
	wchar_t* wc = new wchar_t[cSize];
	size_t tmp = 0;
	mbstowcs_s(&tmp, wc, cSize, text, cSize);
	return wc;
}
char* va(const char* fmt, ...)
{
	va_list argList;
	va_start(argList, fmt);
	char buffer[0x2000];
	vsprintf(buffer, fmt, argList);
	va_end(argList);
	return buffer;
	delete[] buffer;
}
char* concat(const char* text, ...)
{
	va_list list;
	char buffer[0x1000];
	va_start(list, text);
	vsprintf(buffer, text, list);
	va_end(list);
	char* result = (char*)malloc(strlen(buffer) + 1);
	strcpy(result, buffer);

	return result;
}

BOOL FileExists(CONST PCHAR FilePath)
{
	if (GetFileAttributes(FilePath) == -1)
	{
		DWORD LastError = GetLastError();

		if (LastError == ERROR_FILE_NOT_FOUND || LastError == ERROR_PATH_NOT_FOUND)
			return FALSE;
	}

	return TRUE;
}

short PreviousButton;
XINPUT_STATE Buttons;
bool XKeyDown(XINPUT_STATE State, short Button)
{
	return (State.Gamepad.wButtons & (Button)) ? true : false;
}

int detour_count = 0;
byte* stubAlloc = nullptr;
bool stubSpaceUsed[0x200];
unsigned long* detour::alloc_stub()
{
	static unsigned int nextFreeIndex = 0;
	for (unsigned int i = nextFreeIndex; i < sizeof(stubSpaceUsed); i++)
	{
		if (stubSpaceUsed[i])
			continue;

		stubSpaceUsed[i] = true;
		nextFreeIndex = i + 1;
		return reinterpret_cast<unsigned long*>(stubAlloc + i * 0x80);
	}

	return nullptr;
}

unsigned long revertBranch(byte* addr, unsigned long instr)
{
	const uintptr_t BRANCH_MASK = 0x3FFFFFE;
	unsigned long ret = 0;

	if (instr < 0x4A000000)
		ret = reinterpret_cast<uintptr_t>(addr) + (instr & BRANCH_MASK);
	else
		ret = reinterpret_cast<uintptr_t>(addr) - (~instr & BRANCH_MASK) & ~3;

	return ret;
}

void FreeStub(void* stub)
{
	const uintptr_t STUB_SIZE = 0x80;
	const uintptr_t STUB_MASK = ~(STUB_SIZE - 1);

	uintptr_t stubAddress = reinterpret_cast<uintptr_t>(stub);

	if (stubAddress < reinterpret_cast<uintptr_t>(stubAlloc) || stubAddress >= reinterpret_cast<uintptr_t>(stubAlloc + 0x10000))
		return;

	uintptr_t stubBaseAddress = stubAddress & STUB_MASK;
	memset(reinterpret_cast<void*>(stubBaseAddress), 0, STUB_SIZE);

	int index = static_cast<int>((stubBaseAddress - reinterpret_cast<uintptr_t>(stubAlloc)) / STUB_SIZE);
	stubSpaceUsed[index] = false;
}

void detour::setup_detour(uint32_t address, unsigned long destination, bool should_have_stub)
{
	const int NUM_INSTRUCTIONS = 4;
	const int MAX_STUB_SIZE = 4 + (4 * NUM_INSTRUCTIONS);

	this->address = reinterpret_cast<unsigned long*>(address);
	this->destination = destination;
	memcpy(this->originalStub, reinterpret_cast<void*>(address), sizeof(this->originalStub));

	if (should_have_stub)
	{
		if (!stubAlloc)
			stubAlloc = reinterpret_cast<byte*>(XEncryptedAlloc(0x10000));

		this->savestub = alloc_stub();
		this->invoke = reinterpret_cast<StubCallback>(this->savestub);
	}
	else
		this->savestub = nullptr;


	if (!this->address)
		return;

	if (this->savestub)
	{
		unsigned long* pFunc = reinterpret_cast<unsigned long*>(this->address);

		int stubSize = NUM_INSTRUCTIONS;
		for (int i = 0; i < NUM_INSTRUCTIONS; i++)
		{
			if ((pFunc[i] & 0xFC000002) == 0x48000000)
				stubSize += 4;
			else
				stubSize += 1;
		}

		if (stubSize <= MAX_STUB_SIZE)
		{
			for (int i = 0, stubIndex = 0; i < 4; i++)
			{
				if ((pFunc[i] & 0xFC000002) == 0x48000000)
				{
					unsigned long calladdr = revertBranch((byte*)&pFunc[i], pFunc[i]);
					this->savestub[stubIndex] = 0x3D600000 | (calladdr >> 16);
					this->savestub[stubIndex + 1] = 0x616B0000 | (calladdr & 0xFFFF);
					this->savestub[stubIndex + 2] = 0x7D6903A6;
					this->savestub[stubIndex + 3] = 0x4E800421;
					stubIndex += 4;
				}
				else
				{
					this->savestub[stubIndex] = pFunc[i];
					stubIndex++;
				}
			}

			unsigned long jumpback = (unsigned long)this->address + 0x10;
			this->savestub[stubSize - 4] = 0x3D800000 | (jumpback >> 16); // lis r12, addrhi
			this->savestub[stubSize - 3] = 0x618C0000 | (jumpback & 0xFFFF); // ori r12, r12, addrlo
			this->savestub[stubSize - 2] = 0x7D8903A6; // mtctr r12
			this->savestub[stubSize - 1] = 0x4E800420; // bctr
		}
		else
		{
			printf("Stub limit reached");
		}
	}

	this->address[0] = ((this->destination & 0x8000) ? 0x3D600000 + (((this->destination >> 16) & 0xFFFF) + 1) : 0x3D600000 + ((this->destination >> 16) & 0xFFFF));
	this->address[1] = 0x396B0000 + (this->destination & 0xFFFF);
	this->address[2] = 0x7D6903A6;
	this->address[3] = 0x4E800420;

	detour_count++;
}

detour::~detour()
{
	detour_count--;
	if (this->address)
		std::memcpy(this->address, this->originalStub, sizeof(this->originalStub));

	if (this->savestub)
	{
		FreeStub(this->savestub);
		this->savestub = nullptr;
	}

	this->address = nullptr;

	if (!detour_count)
		XEncryptedFree(stubAlloc);
}

float ScaledSize(float current, float base, float min, float factor, float distance)
{
	float Size = current + base - ((current / factor) * distance);

	if (Size > current)
		Size = current;

	if (Size < min)
		Size = min;
	return Size;
}
DWORD BytesRead, BytesWritten;
BOOL WriteFileAlt(PCHAR Path, LPCVOID Buffer, DWORD dwBytesToWrite)
{
	HANDLE hFile = CreateFile(Path, GENERIC_WRITE, FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
	if (hFile == INVALID_HANDLE_VALUE)
	{
		CloseHandle(hFile); return FALSE;
	}
	WriteFile(hFile, Buffer, dwBytesToWrite, &BytesRead, NULL);
	CloseHandle(hFile);
	return TRUE;
}