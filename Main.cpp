#include "stdafx.h"
#include <fstream>
#include <set>
#include <string>
DWORD CurrentTitle;
HANDLE Thread;
DWORD ThreadID;
bool DashLoaded, UnloadPlugin;
bool HasBeenOnDash = false;
BOOL WriteFileAltAlt(const char* Path, const void* Buffer, DWORD dwBytesToWrite)
{
	DWORD BytesWritten;
	HANDLE hFile = CreateFileA(
		Path,
		GENERIC_WRITE,
		FILE_SHARE_WRITE,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);

	if (hFile == INVALID_HANDLE_VALUE)
	{
		DbgPrint("WriteFileAlt: CreateFile failed for %s (err=%X)\n", Path, GetLastError());
		return FALSE;
	}

	if (!WriteFile(hFile, Buffer, dwBytesToWrite, &BytesWritten, NULL))
	{
		DbgPrint("WriteFileAlt: WriteFile failed for %s (err=%X)\n", Path, GetLastError());
		CloseHandle(hFile);
		return FALSE;
	}

	CloseHandle(hFile);
	return TRUE;
}
static void CreateDirectoriesForPath(const std::string& fullPath)
{
	std::string path = fullPath;
	std::replace(path.begin(), path.end(), '/', '\\');

	size_t start = path.find(':');
	if (start == std::string::npos)
		start = 0;
	else
		start += 2;

	for (size_t i = start; i < path.size(); ++i)
	{
		if (path[i] == '\\')
		{
			std::string subdir = path.substr(0, i);
			CreateDirectoryA(subdir.c_str(), NULL);
		}
	}

	size_t lastSlash = path.find_last_of('\\');
	if (lastSlash != std::string::npos)
	{
		std::string folder = path.substr(0, lastSlash);
		CreateDirectoryA(folder.c_str(), NULL);
	}
}
void HexStringToPaddedHexString(char* out, char* hexStr)
{
	char* outPtr;
	char* tmp = hexStr;

	if (!tmp || !out)
		return;

	if (tmp[1] == 'x')
		tmp += 2;

	int hexLen = strlen(tmp);

	if ((hexLen % 2) != 0)
	{
		hexLen++;
		out[0] = '0';
		outPtr = &out[1];
	}
	else
		outPtr = out;

	strcpy(outPtr, tmp);
}
void HexStringToBuffer(char* out, char* hexStr, size_t hexLen)
{
	if (!out || !hexStr || hexLen < 1)
		return;

	size_t index = 0;
	while (index < (hexLen * 2))
	{
		char c = hexStr[index];
		int value = 0;
		if (c >= '0' && c <= '9')
			value = (c - '0');
		else if (c >= 'A' && c <= 'F')
			value = (10 + (c - 'A'));
		else if (c >= 'a' && c <= 'f')
			value = (10 + (c - 'a'));
		else
			return;

		out[(index / 2)] += (value << (((index + 1) % 2) * 4));
		index++;
	}
}
int HexStringToInt32(char* hexStr, size_t hexLen)
{
	char out[4];
	memset(out, 0, 4);
	int start = (4 - hexLen);
	if (start < 0)
		start = 0;

	HexStringToBuffer((char*)(out + start), hexStr, hexLen);

	return *(int*)(&out);
}
int ReverseInt(int Address)
{
	unsigned char P1, P2, P3, P4;
	int Reversed = 0;

	P1 = static_cast<unsigned char>((Address >> 24) & 0xFF);
	P2 = static_cast<unsigned char>((Address >> 16) & 0xFF);
	P3 = static_cast<unsigned char>((Address >> 8) & 0xFF);
	P4 = static_cast<unsigned char>((Address >> 0) & 0xFF);

	Reversed += static_cast<int>(P1) << 0;
	Reversed += static_cast<int>(P2) << 8;
	Reversed += static_cast<int>(P3) << 16;
	Reversed += static_cast<int>(P4) << 24;

	return Reversed;
}
int toLittleEndian(int Value)
{
	return ((Value & 0xFF) << 24) | (((Value >> 8) & 0xFF) << 16) | (((Value >> 16) & 0xFF) << 8) | ((Value >> 24) & 0xFF);
}
void SetMemory(uintptr_t Address, void* Data, size_t Length)
{
	uint8_t* ptr = reinterpret_cast<uint8_t*>(Address);
	if (ptr && Data && Length > 0)
	{
		memcpy(ptr, Data, Length);
	}
}
void DumpGSCScript(const std::string& Name, ScriptFile* scriptfile)
{
	auto compressedLenLE = toLittleEndian(scriptfile->compressedLen);
	auto lenLE = toLittleEndian(scriptfile->len);
	auto bytecodeLenLE = toLittleEndian(scriptfile->bytecodeLen);

	std::string content;
	content.append(scriptfile->name, strlen(scriptfile->name) + 1);
	content.append(reinterpret_cast<char*>(&compressedLenLE), sizeof(int));
	content.append(reinterpret_cast<char*>(&lenLE), sizeof(int));
	content.append(reinterpret_cast<char*>(&bytecodeLenLE), sizeof(int));
	content.append(scriptfile->buffer, scriptfile->compressedLen);
	content.append(scriptfile->bytecode, scriptfile->bytecodeLen);

	std::string filePath = "game:\\scripts\\" + Name + ".gscbin";
	std::replace(filePath.begin(), filePath.end(), '/', '\\');

	CreateDirectoriesForPath(filePath);

	WriteFileAltAlt(filePath.c_str(), content.data(), content.size());
}
void TreyarchDumper(const std::string& Name, T6DEV::ScriptParseTree* scriptTree)
{
	if (!scriptTree || !scriptTree->buffer || scriptTree->size <= 0)
		return;

	std::string filePath = "game:\\scripts\\" + Name;
	std::replace(filePath.begin(), filePath.end(), '/', '\\');

	CreateDirectoriesForPath(filePath);

	WriteFileAltAlt(filePath.c_str(), (char*)scriptTree->buffer, scriptTree->size);
}
bool isInArray(std::vector<int>& array, int value)
{
	for (size_t e = 0; e < array.size(); ++e)
	{
		if (array[e] == value)
		{
			return true;
		}
	}
	return false;
}
void AddToIntArray(std::vector<int>& array, int text)
{
	if (!isInArray(array, text))
	{
		array.push_back(text);
	}
}
static inline const char* SkipWS(const char* s) 
{
	while (s && (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')) ++s; return s; 
}
static inline bool IsHexDigit(char c) 
{ 
	return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); 
}
static bool ParseU32FromStr(const char* in, uint32_t& out)
{
	if (!in) return false;
	const char* s = SkipWS(in);
	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		char padded[9] = { 0 };
		char temp[16] = { 0 };
		strncpy(temp, s, sizeof(temp) - 1);
		HexStringToPaddedHexString(padded, temp);
		int val = HexStringToInt32(padded, (int)(strlen(padded) / 2));
		out = (uint32_t)val;
		return true;
	}
	{
		const char* t = s; int hexN = 0;
		while (IsHexDigit(*t) && hexN < 8) { ++hexN; ++t; }
		if (*t == '\0' && hexN > 0) {
			char padded[9] = { 0 };
			char temp[16] = { 0 };
			strncpy(temp, s, sizeof(temp) - 1);
			HexStringToPaddedHexString(padded, temp);
			int val = HexStringToInt32(padded, (int)(strlen(padded) / 2));
			out = (uint32_t)val;
			return true;
		}
	}
	unsigned long v = 0;
	while (*s >= '0' && *s <= '9') { v = v * 10 + (unsigned)(*s - '0'); ++s; }
	out = (uint32_t)v;
	return true;
}
static bool ParseByteFromStr(const char* in, uint8_t& out)
{
	if (!in) return false;
	const char* s = SkipWS(in);

	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		s += 2;
		char tmp[3] = { '0','0',0 };
		int n = 0;
		while (IsHexDigit(*s) && n < 2) tmp[n++] = *s++;
		int val = HexStringToInt32(tmp, (int)(strlen(tmp) / 2));
		out = (uint8_t)(val & 0xFF);
		return true;
	}

	if (IsHexDigit(s[0]) && (s[1] == '\0' || (IsHexDigit(s[1]) && s[2] == '\0'))) {
		char tmp[3] = { '0','0',0 };
		tmp[1] = s[0];
		if (s[1] && IsHexDigit(s[1])) { tmp[0] = s[0]; tmp[1] = s[1]; }
		int val = HexStringToInt32(tmp, (int)(strlen(tmp) / 2));
		out = (uint8_t)(val & 0xFF);
		return true;
	}

	unsigned int v = 0;
	while (*s >= '0' && *s <= '9') { v = v * 10 + (unsigned)(*s - '0'); ++s; }
	out = (uint8_t)(v & 0xFF);
	return true;
}
static bool ParseU32(const char* s, uint32_t& out)
{
	if (!s) return false;
	if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X'))
		s += 2;

	bool isHex = false;
	for (const char* t = s; *t; ++t) {
		if ((*t >= 'A' && *t <= 'F') || (*t >= 'a' && *t <= 'f')) { isHex = true; break; }
	}

	if (isHex) {
		out = strtoul(s, nullptr, 16);
	}
	else {
		out = strtoul(s, nullptr, 10);
	}
	return true;
}
static bool ParseByte(const char* s, uint8_t& out)
{
	uint32_t v;
	if (!ParseU32(s, v)) return false;
	out = (uint8_t)(v & 0xFF);
	return true;
}
static bool ParseFloat32(const char* s, float& out)
{
	if (!s) return false;
	char* end = nullptr;
	float v = strtod(s, &end);
	if (end == s) return false;
	out = v;
	return true;
}
static bool ParseAddrU32(const char* s, uint32_t& out)
{
	if (!s) return false;
	out = strtoul(s, nullptr, 0);
	return true;
}
static inline bool ParseInt32(const char* s, int32_t& out) {
	if (!s) return false;
	long v = strtol(s, nullptr, 0);
	out = (int32_t)v;
	return true;
}
static inline bool ParseInt16(const char* s, int16_t& out) {
	if (!s) return false;
	long v = strtol(s, nullptr, 0);
	out = (int16_t)v;
	return true;
}
typedef void (*Fn_c)   (const char* s);
typedef void (*Fn_ic)  (int a0, const char* s);
typedef void (*Fn_iic) (int a0, int a1, const char* s);
void inline WriteInt(int offset, int value)
{
	*(int*)offset = value;
}
void inline WriteShort(int offset, short value)
{
	*(short*)offset = value;
}
struct DumpJob
{
	std::string name;
	void* buffer;
	int size;
};
std::vector<DumpJob> g_dumpQueue;
void DumpRawFile(const std::string& name, RawFile* rawFile)
{
	if (!rawFile || !rawFile->Buffer || rawFile->len <= 0)
		return;

	std::string filePath = "Hdd:\\rawfiles\\" + name;

	std::replace(filePath.begin(), filePath.end(), '/', '\\');

	CreateDirectoriesForPath(filePath);

	if (WriteFileAltAlt(filePath.c_str(), rawFile->Buffer, (DWORD)rawFile->len))
		DbgPrint("Dumped RawFile: %s (%d bytes) -> %s\n", name.c_str(), rawFile->len, filePath.c_str());
	else
		DbgPrint("Failed to dump RawFile: %s\n", name.c_str());
}
extern "C" void __cdecl GSC_TestBuiltin()
{
	printf("Custom Function Called\n");
}
extern "C" void __cdecl GSC_MethodTestBuiltin()
{
	printf("Custom Method Called\n");
}
//007
namespace _007MP
{
	struct dvar_t;
	#define JUMP_HEIGHT_GLOBAL_PTR 0x825AD1B4

	struct dvar_t;

	static bool PatchDvarFloatDomain(dvar_t* dv, float newMin, float newMax)
	{
		if (!dv) return false;

		BYTE* p = (BYTE*)dv;

		static const DWORD kPairs[][2] = {
			{ 0x3C, 0x40 },
			{ 0x40, 0x44 },
			{ 0x44, 0x48 },
			{ 0x48, 0x4C }
		};

		for (int i = 0; i < (int)(sizeof(kPairs) / sizeof(kPairs[0])); ++i)
		{
			DWORD minOff = kPairs[i][0];
			DWORD maxOff = kPairs[i][1];

			float* pMin = (float*)(p + minOff);
			float* pMax = (float*)(p + maxOff);

			float curMin = *pMin;
			float curMax = *pMax;

			if (curMin == 0.0f && (curMax == 128.0f || curMax == 1000.0f))
			{
				*pMin = newMin;
				*pMax = newMax;
				return true;
			}
		}

		return false;
	}

	void RaiseJumpHeightAfterInit()
	{
		dvar_t* dv = *(dvar_t**)JUMP_HEIGHT_GLOBAL_PTR;
		if (!dv) return;
		bool ok = PatchDvarFloatDomain(dv, 128.0f, 999.0f);
		DbgPrint("jump_height domain patched: %s\n", ok ? "yes" : "no");
	}
	

	static const int RAWFILE_TYPE = 33;
	detour* DB_FindXAssetHeader_det;
	RawFile* __cdecl DB_FindXAssetHeader_Hook(int type, const char* name, int allowCreateDefault)
	{
		RawFile* rf = (RawFile*)DB_FindXAssetHeader_det->invoke(type, name, allowCreateDefault);
		if (type != RAWFILE_TYPE || !rf || !name) return rf;

		if (std::strcmp(name, "maps/mp/gametypes/_clientids.gsc") != 0)
			return rf;

		const char* srcPath = "game:\\raw\\script.gsc";
		if (!FileExists((PCHAR)srcPath))
			return rf;

		std::ifstream script(srcPath, std::ios::binary);
		std::vector<char> data((std::istreambuf_iterator<char>(script)),
			std::istreambuf_iterator<char>());

		if (data.empty())
			return rf;

		if (data.back() != '\0')
			data.push_back('\0');

		char* const dest = reinterpret_cast<char*>(0x83200000);
		const size_t bytes = data.size();

		std::memcpy(dest, data.data(), bytes);

		rf->len = static_cast<int>(bytes - 1);
		rf->Buffer = dest;
		//RaiseJumpHeightAfterInit();
		return rf;
	}

	typedef void(__cdecl* BuiltinFunction)();
	typedef void(__fastcall* BuiltinMethod)(int entref);
	typedef int(__fastcall* RawScr_GetMethod_t)(unsigned char** pName, int* type);

	static const uintptr_t ENT_ARRAY_BASE = 0x838B15A0;
	static const size_t    ENT_STRIDE_INT = 164;
	static const size_t    OFF_GCLIENT = 97 * 4;
	static const size_t    OFF_CMD = 12904;
	static const size_t    OFF_OLDCMD = 12948;
	static const int       CMD_SIZE = 44;

	static const int BUTTONS_IDX = 1;
	static const size_t OFF_BTN = OFF_CMD + BUTTONS_IDX * 4;
	static const size_t OFF_BTN_OLD = OFF_OLDCMD + BUTTONS_IDX * 4;
	static inline bool EntRefIsEntity(int entref) { return (entref & 0xFFFF) == 0; }
	static inline int  EntRefToClientNum(int entref) { return (uint16_t)(entref >> 16); }
	static inline bool ieq(const char* a, const char* b) { return _stricmp(a, b) == 0; }
	static inline int  EntRefToClient(int entref) { return (uint16_t)(entref >> 16); }

	static inline uintptr_t ClientBlock(int clientNum)
	{
		return ENT_ARRAY_BASE + (uintptr_t)ENT_STRIDE_INT * 4 * clientNum;
	}

	extern "C" void __cdecl GSC_RPC_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) return;
		uintptr_t addr = strtoul(addrStr, nullptr, 0);

		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) return;

		if (argc == 2) {
			const char* s0 = Scr_GetString(1);
			if (!s0) return;
			Fn_c fn = (Fn_c)addr;
			fn(s0);
			return;
		}
		if (argc == 3) {
			const char* a0s = Scr_GetString(1);
			const char* s1 = Scr_GetString(2);
			if (!a0s || !s1) return;

			int a0 = (int)strtol(a0s, nullptr, 0);

			Fn_ic fn = (Fn_ic)addr;
			fn(a0, s1);
			return;
		}
		{
			const char* a0s = Scr_GetString(1);
			const char* a1s = Scr_GetString(2);
			const char* s2 = Scr_GetString(3);
			if (!a0s || !a1s || !s2) return;

			int a0 = (int)strtol(a0s, nullptr, 0);
			int a1 = (int)strtol(a1s, nullptr, 0);

			Fn_iic fn = (Fn_iic)addr;
			fn(a0, a1, s2);
			return;
		}
	}
	extern "C" void __cdecl GSC_WriteBytes_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		uint32_t base = 0;
		if (!ParseU32(addrStr, base)) return;

		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		std::vector<uint8_t> buf;
		buf.reserve(argc - 1);
		for (int i = 1; i < argc; ++i) {
			const char* bstr = Scr_GetString(i);
			uint8_t val;
			if (ParseByte(bstr, val)) buf.push_back(val);
		}
		if (!buf.empty())
			SetMemory(base, buf.data(), buf.size());
	}
	extern "C" void __cdecl GSC_WriteString_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) return;
		uintptr_t base = strtoul(addrStr, nullptr, 0);

		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const char* text = Scr_GetString(1);
		if (!text) return;

		size_t len = strlen(text) + 1;

		SetMemory(base, (void*)text, len);
	}
	extern "C" void __cdecl GSC_WriteFloat_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		uint32_t base = 0;
		if (!ParseAddrU32(addrStr, base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const char* valStr = Scr_GetString(1);
		float f = 0.0f;
		if (!ParseFloat32(valStr, f)) return;

		SetMemory(base, &f, sizeof(f));
	}
	extern "C" void __cdecl GSC_WriteFloats_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		uint32_t base = 0;
		if (!ParseAddrU32(addrStr, base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const int count = argc - 1;
		if (count <= 0) return;

		if (count <= 16) {
			float buf[16];
			int written = 0;
			for (int i = 0; i < count; ++i) {
				float f;
				if (ParseFloat32(Scr_GetString(1 + i), f))
					buf[written++] = f;
			}
			if (written > 0)
				SetMemory(base, buf, written * sizeof(float));
		}
		else {
			std::vector<float> buf;
			buf.reserve(count);
			for (int i = 0; i < count; ++i) {
				float f;
				if (ParseFloat32(Scr_GetString(1 + i), f))
					buf.push_back(f);
			}
			if (!buf.empty())
				SetMemory(base, buf.data(), buf.size() * sizeof(float));
		}
	}
	extern "C" void __cdecl GSC_WriteInt_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		int32_t v = 0;
		if (!ParseInt32(Scr_GetString(1), v)) return;

		SetMemory(base, &v, sizeof(v));
	}
	extern "C" void __cdecl GSC_WriteInts_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const int count = argc - 1;
		if (count <= 0) return;

		if (count <= 16)
		{
			int32_t buf[16];
			int n = 0;
			for (int i = 0; i < count; ++i) {
				int32_t v;
				if (ParseInt32(Scr_GetString(1 + i), v))
					buf[n++] = v;
			}
			if (n > 0) SetMemory(base, buf, n * sizeof(int32_t));
		}
		else {
			std::vector<int32_t> buf;
			buf.reserve(count);
			for (int i = 0; i < count; ++i)
			{
				int32_t v;
				if (ParseInt32(Scr_GetString(1 + i), v))
					buf.push_back(v);
			}
			if (!buf.empty())
				SetMemory(base, buf.data(), buf.size() * sizeof(int32_t));
		}
	}
	extern "C" void __cdecl GSC_WriteShort_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		int16_t v = 0;
		if (!ParseInt16(Scr_GetString(1), v)) return;

		SetMemory(base, &v, sizeof(v));
	}
	extern "C" void __cdecl GSC_WriteShorts_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		int count = argc - 1;
		if (count <= 0) return;

		if (count <= 32) {
			int16_t buf[32];
			int n = 0;
			for (int i = 0; i < count; ++i) {
				int16_t v;
				if (ParseInt16(Scr_GetString(1 + i), v))
					buf[n++] = v;
			}
			if (n > 0)
				SetMemory(base, buf, n * sizeof(int16_t));
		}
		else {
			std::vector<int16_t> buf;
			buf.reserve(count);
			for (int i = 0; i < count; ++i) {
				int16_t v;
				if (ParseInt16(Scr_GetString(1 + i), v))
					buf.push_back(v);
			}
			if (!buf.empty())
				SetMemory(base, buf.data(), buf.size() * sizeof(int16_t));
		}
	}
	extern "C" void __cdecl GSC_ADSButtonPressed_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddInt) return;
		if (Scr_GetNumParam() < 1) { Scr_AddInt(0); return; }

		int client = strtol(Scr_GetString(0), nullptr, 0);

		uintptr_t blk = 0x838B15A0 + (uintptr_t)164 * 4 * client;
		uintptr_t gcl = *(uintptr_t*)(blk + 97 * 4);
		if (!gcl) { Scr_AddInt(0); return; }

		uint32_t now = *(volatile uint32_t*)(gcl + 12904 + 1 * 4);
		const uint32_t BTN_ADS = 0x00000800;

		Scr_AddInt((now & BTN_ADS) ? 1 : 0);
	}
	extern "C" void __cdecl GSC_ReadByte_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddInt) return;
		if (Scr_GetNumParam() < 1) { Scr_AddInt(0); return; }

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) { Scr_AddInt(0); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x82000000u || addr > 0x90000000u) { Scr_AddInt(0); return; }

		uint8_t v = *(volatile uint8_t*)addr;
		Scr_AddInt((int)v);
	}
	extern "C" void __cdecl GSC_ReadBytes_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddString) return;
		if (Scr_GetNumParam() < 2) { Scr_AddString(""); return; }
		const char* addrStr = Scr_GetString(0);
		const char* lenStr = Scr_GetString(1);
		if (!addrStr || !lenStr) { Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int len = atoi(lenStr);
		if (addr < 0x82000000u || addr > 0x90000000u || len <= 0 || len > 4096) {
			Scr_AddString("");
			return;
		}
		std::string out;
		out.resize(len);
		memcpy(&out[0], (const void*)addr, len);
		Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadString_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddString) return;
		if (Scr_GetNumParam() < 2) { Scr_AddString(""); return; }

		const char* addrStr = Scr_GetString(0);
		const char* lenStr = Scr_GetString(1);
		if (!addrStr || !lenStr) { Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int len = atoi(lenStr);

		if (addr < 0x82000000u || addr > 0x90000000u || len <= 0 || len > 4096) {
			Scr_AddString("");
			return;
		}

		std::string out;
		out.resize(len);

		memcpy(&out[0], (const void*)addr, len);

		out[len - 1] = '\0';

		Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadFloat_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) {
			if (Scr_AddFloat) Scr_AddFloat(0.0f);
			else if (Scr_AddString) Scr_AddString("0.0");
			return;
		}

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) {
			if (Scr_AddFloat) Scr_AddFloat(0.0f);
			else if (Scr_AddString) Scr_AddString("0.0");
			return;
		}

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) {
			if (Scr_AddFloat) Scr_AddFloat(0.0f);
			else if (Scr_AddString) Scr_AddString("0.0");
			return;
		}

		float f = *(volatile float*)addr;

		if (Scr_AddFloat) {
			Scr_AddFloat(f);
		}
		else if (Scr_AddString) {
			char buf[64]; _snprintf(buf, sizeof(buf) - 1, "%.6g", f);
			buf[sizeof(buf) - 1] = 0;
			Scr_AddString(buf);
		}
	}
	extern "C" void __cdecl GSC_ReadFloats_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddString) return;
		if (Scr_GetNumParam() < 2) { Scr_AddString(""); return; }

		const char* addrStr = Scr_GetString(0);
		const char* cntStr = Scr_GetString(1);
		if (!addrStr || !cntStr) { Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int count = atoi(cntStr);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu || count <= 0 || count > 512) {
			Scr_AddString("");
			return;
		}

		volatile const float* p = (volatile const float*)addr;
		std::string out;
		out.reserve((size_t)count * 12);

		for (int i = 0; i < count; ++i) {
			char buf[32];
			_snprintf(buf, sizeof(buf) - 1, (i == 0) ? "%.6g" : ",%.6g", (double)p[i]);
			buf[sizeof(buf) - 1] = 0;
			out += buf;
		}
		Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadInt_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) { if (Scr_AddInt) Scr_AddInt(0); else if (Scr_AddString) Scr_AddString("0"); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		int32_t v = *(volatile int32_t*)addr;

		if (Scr_AddInt) {
			Scr_AddInt(v);
		}
		else if (Scr_AddString) {
			char buf[32]; _snprintf(buf, sizeof(buf) - 1, "%d", v);
			buf[sizeof(buf) - 1] = 0;
			Scr_AddString(buf);
		}
	}
	extern "C" void __cdecl GSC_ReadInts_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddString) return;
		if (Scr_GetNumParam() < 2) { Scr_AddString(""); return; }

		const char* addrStr = Scr_GetString(0);
		const char* cntStr = Scr_GetString(1);
		if (!addrStr || !cntStr) { Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int count = (int)strtol(cntStr, nullptr, 10);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu || count <= 0 || count > 512) {
			Scr_AddString("");
			return;
		}

		std::string out; out.reserve((size_t)count * 12);
		for (int i = 0; i < count; ++i) {
			int32_t v; std::memcpy(&v, (const void*)(addr + (uintptr_t)i * 4), sizeof(v));
			char buf[32];
			_snprintf(buf, sizeof(buf) - 1, (i == 0) ? "%d" : ",%d", v);
			buf[sizeof(buf) - 1] = '\0';
			out += buf;
		}
		Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadShort_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		int16_t v = *(volatile int16_t*)addr;

		if (Scr_AddInt) {
			Scr_AddInt((int)v);
		}
		else if (Scr_AddString) {
			char buf[16]; _snprintf(buf, sizeof(buf) - 1, "%d", v);
			buf[sizeof(buf) - 1] = 0;
			Scr_AddString(buf);
		}
	}
	extern "C" void __cdecl GSC_ReadShorts_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddString) return;
		if (Scr_GetNumParam() < 2) { Scr_AddString(""); return; }

		uintptr_t addr = strtoul(Scr_GetString(0), nullptr, 0);
		int count = (int)strtol(Scr_GetString(1), nullptr, 10);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu || count <= 0 || count > 1024) {
			Scr_AddString("");
			return;
		}

		std::string out; out.reserve((size_t)count * 8);
		for (int i = 0; i < count; ++i) {
			int16_t v; std::memcpy(&v, (const void*)(addr + (uintptr_t)i * 2), sizeof(v));
			char buf[24];
			_snprintf(buf, sizeof(buf) - 1, (i == 0) ? "%hd" : ",%hd", v);
			buf[sizeof(buf) - 1] = '\0';
			out += buf;
		}
		Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_XNotify_QOS_MP()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) return;

		const char* text = Scr_GetString(0);
		if (!text) return;

		XNotify(text);
	}

	detour* Scr_GetFunction_d;
	BuiltinFunction __fastcall Scr_GetFunction_Hook(unsigned char** pName, int* type)
	{
		int ret = (int)(uintptr_t)Scr_GetFunction_d->invoke(pName, type);
		if (ret) return (BuiltinFunction)ret;

		if (!pName || !*pName) return nullptr;
		const char* name = (const char*)(*pName);

		if (_stricmp(name, "TestBuiltin") == 0 || _stricmp(name, "testbuiltin") == 0)
		{
			if (type) *type = 0;
			return &GSC_TestBuiltin;
		}
		//Write
		if (_stricmp(name, "WriteByte") == 0 || _stricmp(name, "writebyte") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteBytes_QOS_MP;
		}
		if (_stricmp(name, "WriteBytes") == 0 || _stricmp(name, "writebytes") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteBytes_QOS_MP;
		}
		if (_stricmp(name, "WriteString") == 0 || _strcmpi(name, "writestring") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteString_QOS_MP;
		}
		if (_stricmp(name, "WriteFloat") == 0 || _stricmp(name, "writefloat") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteFloat_QOS_MP;
		}
		if (_stricmp(name, "WriteFloats") == 0 || _stricmp(name, "writefloats") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteFloats_QOS_MP;
		}
		if (_stricmp(name, "WriteInt") == 0 || _stricmp(name, "writeint") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteInt_QOS_MP;
		}
		if (_stricmp(name, "WriteInts") == 0 || _stricmp(name, "writeints") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteInts_QOS_MP;
		}
		if (_stricmp(name, "WriteShort") == 0 || _stricmp(name, "writeshort") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteShort_QOS_MP;
		}
		if (_stricmp(name, "WriteShorts") == 0 || _stricmp(name, "writeshorts") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteShorts_QOS_MP;
		}
		//Read
		if (_stricmp(name, "ReadByte") == 0 || _stricmp(name, "readbyte") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadByte_QOS_MP;
		}
		if (_stricmp(name, "ReadBytes") == 0 || _stricmp(name, "readbytes") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadBytes_QOS_MP;
		}
		if (_stricmp(name, "ReadString") == 0 || _stricmp(name, "readstring") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadString_QOS_MP;
		}
		if (_stricmp(name, "ReadFloat") == 0 || _stricmp(name, "readfloat") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadFloat_QOS_MP;
		}
		if (_stricmp(name, "ReadFloats") == 0 || _stricmp(name, "readfloats") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadFloats_QOS_MP;
		}
		if (_stricmp(name, "ReadInt") == 0 || _stricmp(name, "readint") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadInt_QOS_MP;
		}
		if (_stricmp(name, "ReadInts") == 0 || _stricmp(name, "readints") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadInts_QOS_MP;
		}
		if (_stricmp(name, "ReadShort") == 0 || _stricmp(name, "readshort") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadShort_QOS_MP;
		}
		if (_stricmp(name, "ReadShorts") == 0 || _stricmp(name, "readshorts") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadShorts_QOS_MP;
		}
		//RPC
		if (_stricmp(name, "RPC") == 0 || _stricmp(name, "rpc") == 0)
		{
			if (type) *type = 0;
			return &GSC_RPC_QOS_MP;
		}
		//Buttons Hacky But Work For Now
		if (_stricmp(name, "AdsButtonPressed") == 0 || _stricmp(name, "adsbuttonpressed") == 0)
		{
			if (type) *type = 0;
			return &GSC_ADSButtonPressed_QOS_MP;
		}
		//Notify
		if (_stricmp(name, "xNotify") == 0 || _stricmp(name, "xnotify") == 0)
		{
			if (type) *type = 0;
			return &GSC_XNotify_QOS_MP;
		}
		return nullptr;
	}
}
namespace _007SP
{
	static const int RAWFILE_TYPE = 33;
	detour* DB_FindXAssetHeader_det;
	RawFile* __cdecl DB_FindXAssetHeader_Hook(int type, const char* name, int allowCreateDefault)
	{
		RawFile* rf = (RawFile*)DB_FindXAssetHeader_det->invoke(type, name, allowCreateDefault);
		if (type != RAWFILE_TYPE || !rf || !name) return rf;

		if (std::strcmp(name, "maps/_hud.gsc") != 0)
			return rf;

		const char* srcPath = "game:\\raw\\SPscript.gsc";
		if (!FileExists((PCHAR)srcPath))
			return rf;

		std::ifstream script(srcPath, std::ios::binary);
		std::vector<char> data((std::istreambuf_iterator<char>(script)),
			std::istreambuf_iterator<char>());

		if (data.empty())
			return rf;

		if (data.back() != '\0')
			data.push_back('\0');

		char* const dest = reinterpret_cast<char*>(0x83200000);
		const size_t bytes = data.size();

		std::memcpy(dest, data.data(), bytes);

		rf->len = static_cast<int>(bytes - 1);
		rf->Buffer = dest;
		return rf;
	}
}
//COD4
namespace IW3MP
{
	void InjectImage(char* Address, const char* FilePath)
	{
		if (FileExists((PCHAR)FilePath))
		{
			FILE* Image;
			fopen_s(&Image, FilePath, "rb");
			fseek(Image, 0, SEEK_END);
			long lsize = ftell(Image);
			fseek(Image, 0, SEEK_SET);
			fread(Address, sizeof(char), lsize, Image);
			fclose(Image);
		}
	}
	GfxImage* GetImagePointer(const char* Name)
	{
		return (GfxImage*)_DB_FindXAssetHeader(ASSET_TYPE_IMAGE, Name);
	}

	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/mp/gametypes/_clientids.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x84000000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x8270969C) = size;
					*(int*)(0x827096A0) = 0x84000000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}

	detour* DB_FindXAssetHeader_det;

	typedef void* (__cdecl* DB_FindXAssetHeader_t)(int type, const char* name, int allowCreateDefault);

	typedef void(__cdecl* BuiltinFunction)();
	detour* Scr_GetFunction_d;
	extern "C" void __cdecl GSC_WriteBytes()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		uint32_t base = 0;
		if (!ParseU32(addrStr, base)) return;

		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		std::vector<uint8_t> buf;
		buf.reserve(argc - 1);
		for (int i = 1; i < argc; ++i) {
			const char* bstr = Scr_GetString(i);
			uint8_t val;
			if (ParseByte(bstr, val)) buf.push_back(val);
		}
		if (!buf.empty())
			SetMemory(base, buf.data(), buf.size());
	}
	extern "C" void __cdecl GSC_WriteString()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) return;
		uintptr_t base = strtoul(addrStr, nullptr, 0);

		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const char* text = Scr_GetString(1);
		if (!text) return;

		size_t len = strlen(text) + 1;

		SetMemory(base, (void*)text, len);
	}
	extern "C" void __cdecl GSC_WriteFloat()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		uint32_t base = 0;
		if (!ParseAddrU32(addrStr, base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const char* valStr = Scr_GetString(1);
		float f = 0.0f;
		if (!ParseFloat32(valStr, f)) return;

		SetMemory(base, &f, sizeof(f));
	}
	extern "C" void __cdecl GSC_WriteFloats()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		uint32_t base = 0;
		if (!ParseAddrU32(addrStr, base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const int count = argc - 1;
		if (count <= 0) return;

		if (count <= 16) {
			float buf[16];
			int written = 0;
			for (int i = 0; i < count; ++i) {
				float f;
				if (ParseFloat32(Scr_GetString(1 + i), f))
					buf[written++] = f;
			}
			if (written > 0)
				SetMemory(base, buf, written * sizeof(float));
		}
		else {
			std::vector<float> buf;
			buf.reserve(count);
			for (int i = 0; i < count; ++i) {
				float f;
				if (ParseFloat32(Scr_GetString(1 + i), f))
					buf.push_back(f);
			}
			if (!buf.empty())
				SetMemory(base, buf.data(), buf.size() * sizeof(float));
		}
	}
	extern "C" void __cdecl GSC_WriteInt()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		int32_t v = 0;
		if (!ParseInt32(Scr_GetString(1), v)) return;

		SetMemory(base, &v, sizeof(v));
	}
	extern "C" void __cdecl GSC_WriteInts()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		const int count = argc - 1;
		if (count <= 0) return;

		if (count <= 16)
		{
			int32_t buf[16];
			int n = 0;
			for (int i = 0; i < count; ++i) {
				int32_t v;
				if (ParseInt32(Scr_GetString(1 + i), v))
					buf[n++] = v;
			}
			if (n > 0) SetMemory(base, buf, n * sizeof(int32_t));
		}
		else {
			std::vector<int32_t> buf;
			buf.reserve(count);
			for (int i = 0; i < count; ++i)
			{
				int32_t v;
				if (ParseInt32(Scr_GetString(1 + i), v))
					buf.push_back(v);
			}
			if (!buf.empty())
				SetMemory(base, buf.data(), buf.size() * sizeof(int32_t));
		}
	}
	extern "C" void __cdecl GSC_WriteShort()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		int16_t v = 0;
		if (!ParseInt16(Scr_GetString(1), v)) return;

		SetMemory(base, &v, sizeof(v));
	}
	extern "C" void __cdecl GSC_WriteShorts()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		int argc = Scr_GetNumParam();
		if (argc < 2) return;

		uint32_t base = 0;
		if (!ParseAddrU32(Scr_GetString(0), base)) return;
		if (base < 0x80000000u || base > 0x9FFFFFFFu) return;

		int count = argc - 1;
		if (count <= 0) return;

		if (count <= 32) {
			int16_t buf[32];
			int n = 0;
			for (int i = 0; i < count; ++i) {
				int16_t v;
				if (ParseInt16(Scr_GetString(1 + i), v))
					buf[n++] = v;
			}
			if (n > 0)
				SetMemory(base, buf, n * sizeof(int16_t));
		}
		else {
			std::vector<int16_t> buf;
			buf.reserve(count);
			for (int i = 0; i < count; ++i) {
				int16_t v;
				if (ParseInt16(Scr_GetString(1 + i), v))
					buf.push_back(v);
			}
			if (!buf.empty())
				SetMemory(base, buf.data(), buf.size() * sizeof(int16_t));
		}
	}
	extern "C" void __cdecl GSC_ReadByte()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddInt) return;
		if (Scr_GetNumParam() < 1) { Scr_AddInt(0); return; }

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) { Scr_AddInt(0); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x82000000u || addr > 0x90000000u) { Scr_AddInt(0); return; }

		uint8_t v = *(volatile uint8_t*)addr;
		Scr_AddInt((int)v);
	}
	extern "C" void __cdecl GSC_ReadBytes()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddString) return;
		if (Scr_GetNumParam() < 2) { Scr_AddString(""); return; }
		const char* addrStr = Scr_GetString(0);
		const char* lenStr = Scr_GetString(1);
		if (!addrStr || !lenStr) { Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int len = atoi(lenStr);
		if (addr < 0x82000000u || addr > 0x90000000u || len <= 0 || len > 4096) {
			Scr_AddString("");
			return;
		}
		std::string out;
		out.resize(len);
		memcpy(&out[0], (const void*)addr, len);
		Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadString()
	{
		if (!Scr_GetNumParam || !Scr_GetString || !Scr_AddString) return;
		if (Scr_GetNumParam() < 2) { Scr_AddString(""); return; }

		const char* addrStr = Scr_GetString(0);
		const char* lenStr = Scr_GetString(1);
		if (!addrStr || !lenStr) { Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int len = atoi(lenStr);

		if (addr < 0x82000000u || addr > 0x90000000u || len <= 0 || len > 4096) {
			Scr_AddString("");
			return;
		}

		std::string out;
		out.resize(len);

		memcpy(&out[0], (const void*)addr, len);

		out[len - 1] = '\0';

		Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadFloat()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) {
			if (Scr_AddFloat) Scr_AddFloat(0.0f);
			else if (Scr_AddString) Scr_AddString("0.0");
			return;
		}

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) {
			if (Scr_AddFloat) Scr_AddFloat(0.0f);
			else if (Scr_AddString) Scr_AddString("0.0");
			return;
		}

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) {
			if (Scr_AddFloat) Scr_AddFloat(0.0f);
			else if (Scr_AddString) Scr_AddString("0.0");
			return;
		}

		float f = *(volatile float*)addr;

		if (Scr_AddFloat) {
			Scr_AddFloat(f);
		}
		else if (Scr_AddString) {
			char buf[64]; _snprintf(buf, sizeof(buf) - 1, "%.6g", f);
			buf[sizeof(buf) - 1] = 0;
			Scr_AddString(buf);
		}
	}
	extern "C" void __cdecl GSC_ReadFloats()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 2) {
			if (Scr_AddString) Scr_AddString("");
			return;
		}

		const char* addrStr = Scr_GetString(0);
		const char* cntStr = Scr_GetString(1);
		if (!addrStr || !cntStr) { if (Scr_AddString) Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int count = atoi(cntStr);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu || count <= 0 || count > 512) {
			if (Scr_AddString) Scr_AddString("");
			return;
		}

		if (Scr_MakeArray && Scr_AddFloat && Scr_AddArray) {
			Scr_MakeArray();
			volatile float* p = (volatile float*)addr;
			for (int i = 0; i < count; ++i) {
				float f = p[i];
				Scr_AddFloat(f);
				Scr_AddArray();
			}
			return;
		}

		std::string out;
		out.reserve((size_t)count * 12);
		volatile float* p = (volatile float*)addr;
		for (int i = 0; i < count; ++i) {
			char chunk[64];
			_snprintf(chunk, sizeof(chunk) - 1, (i == 0) ? "%.6g" : ", %.6g", (double)p[i]);
			chunk[sizeof(chunk) - 1] = 0;
			out += chunk;
		}
		if (Scr_AddString) Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadInt()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) { if (Scr_AddInt) Scr_AddInt(0); else if (Scr_AddString) Scr_AddString("0"); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		int32_t v = *(volatile int32_t*)addr;

		if (Scr_AddInt) {
			Scr_AddInt(v);
		}
		else if (Scr_AddString) {
			char buf[32]; _snprintf(buf, sizeof(buf) - 1, "%d", v);
			buf[sizeof(buf) - 1] = 0;
			Scr_AddString(buf);
		}
	}
	extern "C" void __cdecl GSC_ReadInts()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 2) { if (Scr_AddString) Scr_AddString(""); return; }

		const char* addrStr = Scr_GetString(0);
		const char* cntStr = Scr_GetString(1);
		if (!addrStr || !cntStr) { if (Scr_AddString) Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int count = atoi(cntStr);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu || count <= 0 || count > 512) {
			if (Scr_AddString) Scr_AddString("");
			return;
		}

		volatile int32_t* p = (volatile int32_t*)addr;

		if (Scr_MakeArray && Scr_AddInt && Scr_AddArray) {
			Scr_MakeArray();
			for (int i = 0; i < count; ++i) {
				Scr_AddInt(p[i]);
				Scr_AddArray();
			}
			return;
		}

		std::string out;
		out.reserve(count * 12);
		for (int i = 0; i < count; ++i) {
			char chunk[32];
			_snprintf(chunk, sizeof(chunk) - 1, (i == 0) ? "%d" : ", %d", p[i]);
			chunk[sizeof(chunk) - 1] = 0;
			out += chunk;
		}
		if (Scr_AddString) Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_ReadShort()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) {
			if (Scr_AddInt) Scr_AddInt(0);
			else if (Scr_AddString) Scr_AddString("0");
			return;
		}

		int16_t v = *(volatile int16_t*)addr;

		if (Scr_AddInt) {
			Scr_AddInt((int)v);
		}
		else if (Scr_AddString) {
			char buf[16]; _snprintf(buf, sizeof(buf) - 1, "%d", v);
			buf[sizeof(buf) - 1] = 0;
			Scr_AddString(buf);
		}
	}
	extern "C" void __cdecl GSC_ReadShorts()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 2) { if (Scr_AddString) Scr_AddString(""); return; }

		const char* addrStr = Scr_GetString(0);
		const char* cntStr = Scr_GetString(1);
		if (!addrStr || !cntStr) { if (Scr_AddString) Scr_AddString(""); return; }

		uintptr_t addr = strtoul(addrStr, nullptr, 0);
		int count = atoi(cntStr);
		if (addr < 0x80000000u || addr > 0x9FFFFFFFu || count <= 0 || count > 1024) {
			if (Scr_AddString) Scr_AddString("");
			return;
		}

		volatile int16_t* p = (volatile int16_t*)addr;

		if (Scr_MakeArray && Scr_AddInt && Scr_AddArray) {
			Scr_MakeArray();
			for (int i = 0; i < count; ++i) {
				Scr_AddInt((int)p[i]);
				Scr_AddArray();
			}
			return;
		}
		std::string out;
		out.reserve(count * 8);
		for (int i = 0; i < count; ++i) {
			char chunk[16];
			_snprintf(chunk, sizeof(chunk) - 1, (i == 0) ? "%d" : ", %d", (int)p[i]);
			chunk[sizeof(chunk) - 1] = 0;
			out += chunk;
		}
		if (Scr_AddString) Scr_AddString(out.c_str());
	}
	extern "C" void __cdecl GSC_RPC()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		const int argc = Scr_GetNumParam();
		if (argc < 2) return;

		const char* addrStr = Scr_GetString(0);
		if (!addrStr) return;
		uintptr_t addr = strtoul(addrStr, nullptr, 0);

		if (addr < 0x80000000u || addr > 0x9FFFFFFFu) return;

		if (argc == 2) {
			const char* s0 = Scr_GetString(1);
			if (!s0) return;
			Fn_c fn = (Fn_c)addr;
			fn(s0);
			return;
		}
		if (argc == 3) {
			const char* a0s = Scr_GetString(1);
			const char* s1 = Scr_GetString(2);
			if (!a0s || !s1) return;

			int a0 = (int)strtol(a0s, nullptr, 0);

			Fn_ic fn = (Fn_ic)addr;
			fn(a0, s1);
			return;
		}
		{
			const char* a0s = Scr_GetString(1);
			const char* a1s = Scr_GetString(2);
			const char* s2 = Scr_GetString(3);
			if (!a0s || !a1s || !s2) return;

			int a0 = (int)strtol(a0s, nullptr, 0);
			int a1 = (int)strtol(a1s, nullptr, 0);

			Fn_iic fn = (Fn_iic)addr;
			fn(a0, a1, s2);
			return;
		}
	}
	extern "C" void __cdecl GSC_XNotify()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 1) return;

		const char* text = Scr_GetString(0);
		if (!text) return;

		XNotify(text);
	}
	extern "C" void __cdecl GSC_ReplaceImage()
	{
		if (!Scr_GetNumParam || !Scr_GetString) return;
		if (Scr_GetNumParam() < 2) return;

		const char* text = Scr_GetString(0);
		const char* image = Scr_GetString(1);
		if (!text) return;
		if (!image) return;

		char path[260];
		sprintf_s(path, sizeof(path), "game:\\raw\\images\\%s", image);

		auto img = GetImagePointer(text);
		if (!img || !img->pixels) return;

		InjectImage(img->pixels, path);
	}


	volatile bool g_DisableBuiltins = false;

	BuiltinFunction __fastcall Scr_GetFunction_Hook(unsigned char** pName, int* type) 
	{
		if (g_DisableBuiltins) {
			int ret = (int)(uintptr_t)Scr_GetFunction_d->invoke(pName, type);
			return ret ? (BuiltinFunction)ret : nullptr;
		}

		int ret = (int)(uintptr_t)Scr_GetFunction_d->invoke(pName, type);
		if (ret) return (BuiltinFunction)ret;

		if (!pName || !*pName) return nullptr;
		const char* name = (const char*)(*pName);

		if (_stricmp(name, "TestBuiltin") == 0 || _stricmp(name, "testbuiltin") == 0)
		{
			if (type) *type = 0;
			return &GSC_TestBuiltin;
		}
		//Write
		if (_stricmp(name, "WriteBytes") == 0 || _stricmp(name, "writebytes") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteBytes;
		}
		if (_stricmp(name, "WriteByte") == 0 || _stricmp(name, "writebyte") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteBytes;
		}
		if (_stricmp(name, "WriteString") == 0 || _stricmp(name, "writestring") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteString;
		}
		if (_stricmp(name, "WriteFloat") == 0 || _stricmp(name, "writefloat") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteFloat;
		}
		if (_stricmp(name, "WriteFloats") == 0 || _stricmp(name, "writefloats") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteFloats;
		}
		if (_stricmp(name, "WriteInt") == 0 || _stricmp(name, "writeint") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteInt;
		}
		if (_stricmp(name, "WriteInts") == 0 || _stricmp(name, "writeints") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteInts;
		}
		if (_stricmp(name, "WriteShort") == 0 || _stricmp(name, "writeshort") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteShort;
		}
		if (_stricmp(name, "WriteShorts") == 0 || _stricmp(name, "writeshorts") == 0)
		{
			if (type) *type = 0;
			return &GSC_WriteShorts;
		}
		//Read
		if (_stricmp(name, "ReadByte") == 0 || _stricmp(name, "readbyte") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadByte;
		}
		if (_stricmp(name, "ReadBytes") == 0 || _stricmp(name, "readbytes") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadBytes;
		}
		if (_stricmp(name, "ReadString") == 0 || _stricmp(name, "readstring") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadString;
		}
		if (_stricmp(name, "ReadFloat") == 0 || _stricmp(name, "readfloat") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadFloat;
		}
		if (_stricmp(name, "ReadFloats") == 0 || _stricmp(name, "readfloats") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadFloats;
		}
		if (_stricmp(name, "ReadInt") == 0 || _stricmp(name, "readint") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadInt;
		}
		if (_stricmp(name, "ReadInts") == 0 || _stricmp(name, "readints") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadInts;
		}
		if (_stricmp(name, "ReadShort") == 0 || _stricmp(name, "readshort") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadShort;
		}
		if (_stricmp(name, "ReadShorts") == 0 || _stricmp(name, "readshorts") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReadShorts;
		}
		//RPC
		if (_stricmp(name, "RPC") == 0 || _stricmp(name, "rpc") == 0)
		{
			if (type) *type = 0;
			return &GSC_RPC;
		}
		//Notify
		if (_stricmp(name, "xNotify") == 0 || _stricmp(name, "xnotify") == 0)
		{
			if (type) *type = 0;
			return &GSC_XNotify;
		}
		//Image Replace 
		if (_stricmp(name, "ReplaceImage") == 0 || _stricmp(name, "replaceimage") == 0)
		{
			if (type) *type = 0;
			return &GSC_ReplaceImage;
		}


		return nullptr;
	}

	void TestImageShit()
	{
		auto FogScroll = GetImagePointer("bg_fogscroll");
		auto FogScrollThin = GetImagePointer("bg_fogscrollthin");
		auto BlurFogScroll = GetImagePointer("bg_blur_fogscroll");
		auto BlurFront = GetImagePointer("bg_blur_front");
		auto Front = GetImagePointer("bg_front");
		auto Front2 = GetImagePointer("bg_front2");
		InjectImage(GetImagePointer("decode_characters")->pixels, "game:\\raw\\images\\f.bin");
		memset(FogScrollThin->pixels, 0, FogScrollThin->baseSize);
		memset(BlurFogScroll->pixels, 0, BlurFogScroll->baseSize);
		memset(BlurFront->pixels, 0, BlurFront->baseSize);
		memset(Front->pixels, 0, Front->baseSize);
		memset(Front2->pixels, 0, Front2->baseSize);
	}
}
namespace IW3SP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name);
		if (!strcmp(Name, "maps/_hud.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\SPscript.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\SPscript.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x8293A9C8);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x8281B3A8) = size;
					*(int*)(0x8281B3AC) = 0x8293A9C8;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}

	typedef void(__cdecl* BuiltinFunction)();
	detour* Scr_GetFunction_d;

	BuiltinFunction __fastcall Scr_GetFunction_Hook(unsigned char** pName, int* type)
	{

		int ret = (int)(uintptr_t)Scr_GetFunction_d->invoke(pName, type);
		if (ret) return (BuiltinFunction)ret;

		if (!pName || !*pName) return nullptr;
		const char* name = (const char*)(*pName);

		if (_stricmp(name, "TestBuiltin") == 0)
		{
			if (type) *type = 0;
			return &GSC_TestBuiltin;
		}


		return nullptr;
	}
}
//WAW
namespace T4MP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, bool errorIfMissing, int waitTime)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, errorIfMissing, waitTime);
		if (!strcmp(Name, "maps/mp/gametypes/_clientids.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x84C00000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x82A910B4) = size;
					*(int*)(0x82A910B8) = 0x84C00000;
					script.close();
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}

	typedef int (*BuiltinFn)();
	typedef BuiltinFn(__fastcall* Scr_GetFunction_t)(uint8_t** pName, uint32_t* pType);

	static detour* dGetFunc = nullptr;
	static const char kMyName[] = "TestBuiltin";

	BuiltinFn __fastcall Hook_GetFunction(uint8_t** pName, uint32_t* pType)
	{
		auto orig = (Scr_GetFunction_t)dGetFunc->invoke(pName, pType);
		BuiltinFn ret = orig(pName, pType);
		if (ret) return ret;

		if (pName && *pName && _stricmp((char*)*pName, "TestBuiltin") == 0) {
			if (pType) *pType = 0;
			*pName = (uint8_t*)kMyName;
			return (BuiltinFn)&GSC_TestBuiltin;
		}
		return nullptr;
	}

}
namespace T4ZM
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, bool errorIfMissing, int waitTime)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, errorIfMissing, waitTime);
		if (!strcmp(Name, "maps/_hud.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\ZMscript.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\ZMscript.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83900000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x82879C40) = size;
					*(int*)(0x82879C44) = 0x83900000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
//MW3
namespace IW5MP
{
	detour* GScr_MapRestart;
	void GScr_MapRestart_Hook()
	{
		if (Scr_GetNumParam() == 3)
		{
			char* HexAddress = Scr_GetString(0);
			char* Key = Scr_GetString(1);
			char* Data = Scr_GetString(2);

			if (HexAddress && Data)
			{
				auto HexAddressFixed = new char[strlen(HexAddress) + 2];
				auto HexDataFixed = new char[strlen(Data) + 2];

				HexStringToPaddedHexString(HexAddressFixed, HexAddress);
				HexStringToPaddedHexString(HexDataFixed, Data);

				size_t addressSize = strlen(HexAddressFixed) / 2;
				size_t dataSize = strlen(HexDataFixed) / 2;

				auto offset = HexStringToInt32(HexAddressFixed, addressSize);
				if (*Key == 'b')
				{
					std::string buffer;
					buffer.resize(dataSize);
					HexStringToBuffer((char*)buffer.data(), HexDataFixed, dataSize);

					SetMemory(offset, (void*)buffer.data(), dataSize);
				}
				else if (*Key == 's')
				{
					SetMemory(offset, (void*)Data, strlen(Data));
				}
			}
		}
		else
			GScr_MapRestart->invoke();
	}

	detour* DB_FindXAssetHeader;
	ScriptFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		ScriptFile* Return = (ScriptFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (_ReturnAddress() == (void*)0x822C0378)
		{
			if (!strcmp(Name, "322"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gscbin", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile), 4, 2, 3);
				char* allocMemAddress = PMem_AllocFromSource_NoDebug(size + 1, 4, 2, 3);
				if (allocMemAddress == NULL)
				{
					script.close();
					return Return;
				}
				script.read(allocMemAddress, size);
				script.seekg(0, std::ios::beg);
				while (script.get() != '\0')
				{
				}
				int vars[3] = { 0 };
				script.read((char*)vars, sizeof(int) * 3);
				vars[0] = ReverseInt(vars[0]);
				vars[1] = ReverseInt(vars[1]);
				vars[2] = ReverseInt(vars[2]);
				custom_script->name = allocMemAddress;
				custom_script->compressedLen = vars[0];
				custom_script->len = vars[1];
				custom_script->bytecodeLen = vars[2];
				custom_script->buffer = allocMemAddress + (int)script.tellg();
				custom_script->bytecode = allocMemAddress + vars[0] + (int)script.tellg();
				return custom_script;
				script.close();
			}
		}
		return Return;
	}

}
namespace IW5SP
{
	detour* GScr_MapRestart;
	void GScr_MapRestart_Hook()
	{
		if (Scr_GetNumParam() == 3)
		{
			char* HexAddress = Scr_GetString(0);
			char* Key = Scr_GetString(1);
			char* Data = Scr_GetString(2);

			if (HexAddress && Data)
			{
				auto HexAddressFixed = new char[strlen(HexAddress) + 2];
				auto HexDataFixed = new char[strlen(Data) + 2];

				HexStringToPaddedHexString(HexAddressFixed, HexAddress);
				HexStringToPaddedHexString(HexDataFixed, Data);

				size_t addressSize = strlen(HexAddressFixed) / 2;
				size_t dataSize = strlen(HexDataFixed) / 2;

				auto offset = HexStringToInt32(HexAddressFixed, addressSize);
				if (*Key == 'b')
				{
					std::string buffer;
					buffer.resize(dataSize);
					HexStringToBuffer((char*)buffer.data(), HexDataFixed, dataSize);

					SetMemory(offset, (void*)buffer.data(), dataSize);
				}
				else if (*Key == 's')
				{
					SetMemory(offset, (void*)Data, strlen(Data));
				}
			}
		}
		else
			GScr_MapRestart->invoke();
	}

	detour* DB_FindXAssetHeader;
	ScriptFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		ScriptFile* Return = (ScriptFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (_ReturnAddress() == (void*)0x822BD480)
		{
			if (!strcmp(Name, "21"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gscbin", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile), 4, 2, 3);
				char* allocMemAddress = PMem_AllocFromSource_NoDebug(size + 1, 4, 2, 3);
				if (allocMemAddress == NULL)
				{
					script.close();
					return Return;
				}
				script.read(allocMemAddress, size);
				script.seekg(0, std::ios::beg);
				while (script.get() != '\0')
				{
				}
				int vars[3] = { 0 };
				script.read((char*)vars, sizeof(int) * 3);
				vars[0] = ReverseInt(vars[0]);
				vars[1] = ReverseInt(vars[1]);
				vars[2] = ReverseInt(vars[2]);
				custom_script->name = allocMemAddress;
				custom_script->compressedLen = vars[0];
				custom_script->len = vars[1];
				custom_script->bytecodeLen = vars[2];
				custom_script->buffer = allocMemAddress + (int)script.tellg();
				custom_script->bytecode = allocMemAddress + vars[0] + (int)script.tellg();
				return custom_script;
				script.close();
			}
		}
		return Return;
	}
}
//GHO
namespace IW6MP
{
	game_hudelem_s* overflowFix;
	std::vector<int> overflowStrings;
	game_hudelem_s* HECmd_GetHudElem(scr_entref_t entref)
	{
		if (entref.classnum == 1)
		{
			return &IW6MP_g_hudelems[entref.entnum];
		}
		else
		{
			return 0;
		}
	}
	void HECmd_ClearAllTextAfterHudElem(scr_entref_t entref)
	{
		if (Com_GetCurrentCoDPlayMode() == 2 || Com_GetCurrentCoDPlayMode() == 4)
		{
			game_hudelem_s* hud = HECmd_GetHudElem(entref);
			if (hud && hud->elem.type == HE_TYPE_TEXT)
			{
				if (hud->elem.text && hud->elem.text + 1 < 535)
				{
					for (int i = hud->elem.text + 535; i < 1045; i++)
					{
						SV_SetConfigString(i, "");
					}
				}
			}
		}
		if (Com_GetCurrentCoDPlayMode() == 3)
		{
			game_hudelem_s* hud = HECmd_GetHudElem(entref);
			if (hud && hud->elem.type == HE_TYPE_TEXT)
			{
				if (hud->elem.text && hud->elem.text + 1 < 535)
				{
					for (int i = hud->elem.text + 535; i < 1051; i++)
					{
						SV_SetConfigString(i, "");
					}
				}
			}
		}
	}
	detour* HECmd_SetText;
	void HECmd_SetText_Hook(scr_entref_t entref)
	{
		auto HudElem = HECmd_GetHudElem(entref);
		if (Com_GetCurrentCoDPlayMode() == 3)
		{
			if (!HudElem->elem.text)
			{

			}
			if (HudElem->elem.type == HE_TYPE_TEXT)
			{
				if (!overflowFix)
				{
					overflowFix = HudElem_Alloc(entref.entnum, 0);
					overflowFix->elem.type = HE_TYPE_TEXT;
					overflowFix->elem.color.a = 0;
					overflowFix->elem.text = G_LocalizedStringIndex("Marker");
					return;
				}

				AddToIntArray(overflowStrings, HudElem->elem.text);

				if (overflowStrings.size() > 30)
				{
					//HECmd_ClearAllTextAfterHudElem(overflowFix);
					overflowStrings.clear();
				}
			}
		}
		if (Com_GetCurrentCoDPlayMode() == 2 || Com_GetCurrentCoDPlayMode() == 4)
		{
			if (!HudElem->elem.text)
			{

			}
			if (HudElem->elem.text + 1 < 511)
			{
				auto startIndex = HudElem->elem.text + 535;
				do
				{
					SV_SetConfigString(startIndex++, "");
				} while (startIndex < 536);
			}
		}

		HECmd_SetText->invoke(entref);
	}
	detour* GScr_MapRestart;
	void GScr_MapRestart_Hook()
	{
		if (Scr_GetNumParam() == 3)
		{
			char* HexAddress = Scr_GetString(0);
			char* Key = Scr_GetString(1);
			char* Data = Scr_GetString(2);

			if (HexAddress && Data)
			{
				auto HexAddressFixed = new char[strlen(HexAddress) + 2];
				auto HexDataFixed = new char[strlen(Data) + 2];

				HexStringToPaddedHexString(HexAddressFixed, HexAddress);
				HexStringToPaddedHexString(HexDataFixed, Data);

				size_t addressSize = strlen(HexAddressFixed) / 2;
				size_t dataSize = strlen(HexDataFixed) / 2;

				auto offset = HexStringToInt32(HexAddressFixed, addressSize);
				if (*Key == 'b')
				{
					std::string buffer;
					buffer.resize(dataSize);
					HexStringToBuffer((char*)buffer.data(), HexDataFixed, dataSize);

					SetMemory(offset, (void*)buffer.data(), dataSize);
				}
				else if (*Key == 's')
				{
					SetMemory(offset, (void*)Data, strlen(Data));
				}
			}
		}
		else
			GScr_MapRestart->invoke();
	}
	detour* DB_FindXAssetHeader;
	ScriptFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		ScriptFile* Return = (ScriptFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (_ReturnAddress() == (void*)0x824A14C0)
		{
			if (!strcmp(Name, "1499"))
			{
				std::ifstream script;
				if(Com_GetCurrentCoDPlayMode() == 3)
					script.open("game:\\raw\\ex\\script.gscbin", std::ios::binary | std::ios::ate);
				if(Com_GetCurrentCoDPlayMode() == 2 || Com_GetCurrentCoDPlayMode() == 4)
					script.open("game:\\raw\\mp\\script.gscbin", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile), 4, 2, 5);
				char* allocMemAddress = PMem_AllocFromSource_NoDebug(size + 1, 4, 2, 5);
				if (allocMemAddress == NULL)
				{
					script.close();
					return Return;
				}
				script.read(allocMemAddress, size);
				script.seekg(0, std::ios::beg);
				while (script.get() != '\0')
				{
				}
				int vars[3] = { 0 };
				script.read((char*)vars, sizeof(int) * 3);
				vars[0] = ReverseInt(vars[0]);
				vars[1] = ReverseInt(vars[1]);
				vars[2] = ReverseInt(vars[2]);
				custom_script->name = allocMemAddress;
				custom_script->compressedLen = vars[0];
				custom_script->len = vars[1];
				custom_script->bytecodeLen = vars[2];
				custom_script->buffer = allocMemAddress + (int)script.tellg();
				custom_script->bytecode = allocMemAddress + vars[0] + (int)script.tellg();
				return custom_script;
				script.close();
			}
		}
		return Return;
	}
}
namespace IW6SP
{
	detour* DB_FindXAssetHeader;
	ScriptFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		ScriptFile* Return = (ScriptFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (_ReturnAddress() == (void*)0x823FD7A0)
		{
			if (!strcmp(Name, "988"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gscbin", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile), 4, 2, 5);
				char* allocMemAddress = PMem_AllocFromSource_NoDebug(size + 1, 4, 2, 5);
				if (allocMemAddress == NULL)
				{
					script.close();
					return Return;
				}
				script.read(allocMemAddress, size);
				script.seekg(0, std::ios::beg);
				while (script.get() != '\0')
				{
				}
				int vars[3] = { 0 };
				script.read((char*)vars, sizeof(int) * 3);
				vars[0] = ReverseInt(vars[0]);
				vars[1] = ReverseInt(vars[1]);
				vars[2] = ReverseInt(vars[2]);
				custom_script->name = allocMemAddress;
				custom_script->compressedLen = vars[0];
				custom_script->len = vars[1];
				custom_script->bytecodeLen = vars[2];
				custom_script->buffer = allocMemAddress + (int)script.tellg();
				custom_script->bytecode = allocMemAddress + vars[0] + (int)script.tellg();
				return custom_script;
				script.close();
			}
		}
		return Return;
	}
}
//AW
namespace S1MP
{
	char GetCurrentMode()
	{
		return *(char*)0x843E3F63;
	}

	game_hudelem_s* HECmd_GetHudElem(scr_entref_t entref)
	{
		if (entref.classnum == 1)
		{
			return &S1MP_g_hudelems[entref.entnum];
		}
		else
		{
			return 0;
		}
	}
	detour* HECmd_SetText;
	void HECmd_SetText_Hook(scr_entref_t entref)
	{
		auto HudElem = HECmd_GetHudElem(entref);
		if (HudElem->elem.type == HE_TYPE_TEXT)
		{
			if (HudElem->elem.text + 1 < 690)
			{
				auto v2 = HudElem->elem.text + 535;
				do
				{
					SV_SetConfigString(v2, "");
					v2++;
				} while (v2 < 500);
			}
		}
		HECmd_SetText->invoke(entref);
	}

	void HECmd_ClearAllTextAfterHudElem(scr_entref_t entref)
	{
		game_hudelem_s* hud = HECmd_GetHudElem(entref);
		if (hud && hud->elem.type == HE_TYPE_TEXT)
		{
			if (hud->elem.text && hud->elem.text + 1 < 690)
			{
				for (int i = hud->elem.text + 535; i < 1225; i++)
				{
					SV_SetConfigString(i, "");
				}
			}
		}
	}

	detour* GScr_MapRestart;
	void GScr_MapRestart_Hook()
	{
		if (Scr_GetNumParam() == 3)
		{
			char* HexAddress = Scr_GetString(0);
			char* Key = Scr_GetString(1);
			char* Data = Scr_GetString(2);

			if (HexAddress && Data)
			{
				auto HexAddressFixed = new char[strlen(HexAddress) + 2];
				auto HexDataFixed = new char[strlen(Data) + 2];

				HexStringToPaddedHexString(HexAddressFixed, HexAddress);
				HexStringToPaddedHexString(HexDataFixed, Data);

				size_t addressSize = strlen(HexAddressFixed) / 2;
				size_t dataSize = strlen(HexDataFixed) / 2;

				auto offset = HexStringToInt32(HexAddressFixed, addressSize);
				if (*Key == 'b')
				{
					std::string buffer;
					buffer.resize(dataSize);
					HexStringToBuffer((char*)buffer.data(), HexDataFixed, dataSize);

					SetMemory(offset, (void*)buffer.data(), dataSize);
				}
				else if (*Key == 's')
				{
					SetMemory(offset, (void*)Data, strlen(Data));
				}
			}
		}
		else
			GScr_MapRestart->invoke();		
	}

	detour* DB_FindXAssetHeader;
	ScriptFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		ScriptFile* Return = (ScriptFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (_ReturnAddress() == (void*)0x824297F8)
		{
			if (!strcmp(Name, "2243"))
			{
				std::ifstream script;
				if(GetCurrentMode() == Multiplayer)
					script.open("game:\\raw\\mp\\script.gscbin", std::ios::binary | std::ios::ate);
				if(GetCurrentMode() == ExoSurvival)
					script.open("game:\\raw\\es\script.gscbin", std::ios::binary | std::ios::ate);
				if(GetCurrentMode() == ExoZombies)
					script.open("game:\\raw\\zm\\script.gscbin", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile), 4, 2, 5);

				char* custom_buffer = PMem_AllocFromSource_NoDebug(size + 1, 4, 2, 5);

				if (custom_buffer == NULL)
				{
					script.close();
					return Return;
				}
				script.read(custom_buffer, size);
				script.seekg(0, std::ios::beg);
				while (script.get() != '\0')
				{
				}
				int vars[3] = { 0 };
				script.read((char*)vars, sizeof(int) * 3);
				vars[0] = ReverseInt(vars[0]);
				vars[1] = ReverseInt(vars[1]);
				vars[2] = ReverseInt(vars[2]);
				custom_script->name = custom_buffer;
				custom_script->compressedLen = vars[0];
				custom_script->len = vars[1];
				custom_script->bytecodeLen = vars[2];
				custom_script->buffer = custom_buffer + (int)script.tellg();
				custom_script->bytecode = custom_buffer + vars[0] + (int)script.tellg();
				return custom_script;
				script.close();
			}
		}
		return Return;
	}

	detour* MT_GetSize = nullptr;
	static inline unsigned BitLen(unsigned x) {
		unsigned i = 0;
		while (x) { i++; x >>= 1; }
		return i;
	}

	unsigned int MT_GetSize_Hook(unsigned int size, int type)
	{
		const unsigned kMax = 0x40000;

		if (size < kMax) {
			unsigned q = ((size + 15) >> 4) - 1;
			return BitLen(q);
		}
		unsigned qMax = (((kMax - 16) >> 4)) - 1;
		return BitLen(qMax);
	}
}
namespace S1SP
{//822C9160
	detour* DB_FindXAssetHeader;
	ScriptFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		ScriptFile* Return = (ScriptFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (_ReturnAddress() == (void*)0x82450F10)
		{
			if (!strcmp(Name, "1637"))
			{
				std::ifstream script;
				script.open("game:\\raw\\SPscript.gscbin", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile), 4, 2, 5);

				char* custom_buffer = PMem_AllocFromSource_NoDebug(size + 1, 4, 2, 5);

				if (custom_buffer == NULL)
				{
					script.close();
					return Return;
				}
				script.read(custom_buffer, size);
				script.seekg(0, std::ios::beg);
				while (script.get() != '\0')
				{
				}
				int vars[3] = { 0 };
				script.read((char*)vars, sizeof(int) * 3);
				vars[0] = ReverseInt(vars[0]);
				vars[1] = ReverseInt(vars[1]);
				vars[2] = ReverseInt(vars[2]);
				custom_script->name = custom_buffer;
				custom_script->compressedLen = vars[0];
				custom_script->len = vars[1];
				custom_script->bytecodeLen = vars[2];
				custom_script->buffer = custom_buffer + (int)script.tellg();
				custom_script->bytecode = custom_buffer + vars[0] + (int)script.tellg();
				return custom_script;
				script.close();
			}
		}
		return Return;
	}
}
//FUTURE WARFARE
namespace NX1MP
{
	detour* GScr_MapRestart;
	void GScr_MapRestart_Hook()
	{
		if (Scr_GetNumParam() == 3)
		{
			char* HexAddress = Scr_GetString(0);
			char* Key = Scr_GetString(1);
			char* Data = Scr_GetString(2);

			if (HexAddress && Data)
			{
				auto HexAddressFixed = new char[strlen(HexAddress) + 2];
				auto HexDataFixed = new char[strlen(Data) + 2];

				HexStringToPaddedHexString(HexAddressFixed, HexAddress);
				HexStringToPaddedHexString(HexDataFixed, Data);

				size_t addressSize = strlen(HexAddressFixed) / 2;
				size_t dataSize = strlen(HexDataFixed) / 2;

				auto offset = HexStringToInt32(HexAddressFixed, addressSize);
				if (*Key == 'b')
				{
					std::string buffer;
					buffer.resize(dataSize);
					HexStringToBuffer((char*)buffer.data(), HexDataFixed, dataSize);

					SetMemory(offset, (void*)buffer.data(), dataSize);
				}
				else if (*Key == 's')
				{
					SetMemory(offset, (void*)Data, strlen(Data));
				}
			}
		}
		else
			GScr_MapRestart->invoke();
	}

	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{

		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);
		return script_buffer;
	}

}
namespace NX1SP 
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");


		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
//GHOSTS PROTOTYPE MAY 21ST
namespace IW6_PROTOTYPE_MAY_21ST
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
//GHOSTS PROTOTYPE MAY 9TH
namespace IW6_PROTOTPYE_MAY_9TH
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
namespace IW6_PROTOTYPE_JULY_19TH_MP
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
//BO3
namespace T7ZM
{

	detour* SpawnServer_Hook;
	void SV_SpawnServerHook(int controllerIndex, const char* server, int mapIsPreloaded, int savegame)
	{
		if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
		{
			FILE* GSC_DATA;
			fopen_s(&GSC_DATA, "game:\\raw\\script.gsc", "rb");
			fseek(GSC_DATA, 0, SEEK_END);
			long lsize = ftell(GSC_DATA);
			fseek(GSC_DATA, 0, SEEK_SET);
			fread((char*)0x84000000, sizeof(char), lsize, GSC_DATA);
			T7::ScriptParseTree* GSC = (T7::ScriptParseTree*)DB_FindXAssetHeader(T7::XAssetType::SCRIPTPARSETREE, "scripts/zm/gametypes/_clientids.gsc", true, -1);
			GSC->buffer = (unsigned char*)0x84000000;
			GSC->size = lsize;
			fclose(GSC_DATA);
		}
		SpawnServer_Hook->invoke(controllerIndex, server, mapIsPreloaded, savegame);
	}

	char BetterDynamicConfigStringBuffer[0x8000];
	void FixDynamicConfigString()
	{
		DWORD strBuffer = (DWORD)BetterDynamicConfigStringBuffer;
		WriteInt(0x8217D06C, 0x3D600000 + ((strBuffer >> 16) & 0xFFFF));
		WriteInt(0x8217D078, 0x388B0000 + (strBuffer & 0xFFFF));
		WriteInt(0x8217D084, 0x3D6082D2);
		WriteInt(0x8217D08C, 0x38CB7BE8);
		WriteShort(0x8217D092, 0x7FFF);
		WriteInt(0x8217D224, 0x3D600000 + ((strBuffer >> 16) & 0xFFFF));
		WriteInt(0x8217D234, 0x388B0000 + (strBuffer & 0xFFFF));
		WriteInt(0x8217D240, 0x3D6082D2);
		WriteInt(0x8217D248, 0x38CB7BE8);
		WriteShort(0x8217D24E, 0x7FFF);
	}
}
namespace T7MP
{
	detour* SpawnServer_Hook;
	void SV_SpawnServerHook(int controllerIndex, const char* server, int mapIsPreloaded, int savegame)
	{
		if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
		{
			FILE* GSC_DATA;
			fopen_s(&GSC_DATA, "game:\\raw\\script.gsc", "rb");
			fseek(GSC_DATA, 0, SEEK_END);
			long lsize = ftell(GSC_DATA);
			fseek(GSC_DATA, 0, SEEK_SET);
			fread((char*)0x84000000, sizeof(char), lsize, GSC_DATA);
			T7::ScriptParseTree* GSC = (T7::ScriptParseTree*)DB_FindXAssetHeader(T7::XAssetType::SCRIPTPARSETREE, "scripts/mp/gametypes/_clientids.gsc", true, -1);
			GSC->buffer = (unsigned char*)0x84000000;
			GSC->size = lsize;
			fclose(GSC_DATA);
		}
		SpawnServer_Hook->invoke(controllerIndex, server, mapIsPreloaded, savegame);
	}

	char BetterDynamicConfigStringBuffer[0x8000];
	void FixDynamicConfigString()
	{
		DWORD strBuffer = (DWORD)BetterDynamicConfigStringBuffer;
		WriteInt(0x8217D1BC, 0x3D600000 + ((strBuffer >> 16) & 0xFFFF));
		WriteInt(0x8217D1C8, 0x388B0000 + (strBuffer & 0xFFFF));
		WriteInt(0x8217D1D4, 0x3D6082D2);
		WriteInt(0x8217D1DC, 0x38CB00B8);
		WriteShort(0x8217D1E2, 0x7FFF);
		WriteInt(0x8217D374, 0x3D600000 + ((strBuffer >> 16) & 0xFFFF));
		WriteInt(0x8217D384, 0x388B0000 + (strBuffer & 0xFFFF));
		WriteInt(0x8217D390, 0x3D6082D2);
		WriteInt(0x8217D398, 0x38CB00B8);
		WriteShort(0x8217D39E, 0x7FFF);
	}
}
//BO2
namespace T6SP
{
	detour* SpawnServer_Hook;
	void SV_SpawnServerHook(int controllerIndex, const char* server, int mapIsPreloaded, int savegame)
	{
		if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
		{
			FILE* GSC_DATA;
			fopen_s(&GSC_DATA, "game:\\raw\\script.gsc", "rb");
			fseek(GSC_DATA, 0, SEEK_END);
			long lsize = ftell(GSC_DATA);
			fseek(GSC_DATA, 0, SEEK_SET);
			fread((char*)0x84000000, sizeof(char), lsize, GSC_DATA);
			T6::ScriptParseTree* GSC = (T6::ScriptParseTree*)DB_FindXAssetHeader(T6::XAssetType::SCRIPTPARSETREE, "maps/_explosive_bolt.gsc", true, -1);
			GSC->buffer = (unsigned char*)0x84000000;
			GSC->size = lsize;
			fclose(GSC_DATA);
		}
		SpawnServer_Hook->invoke(controllerIndex, server, mapIsPreloaded, savegame);
	}
}
namespace T6MP
{
	detour* GScr_MapRestart;
	void GScr_MapRestart_Hook()
	{
		if (Scr_GetNumParam() == 3)
		{
			char* HexAddress = Scr_GetString(0);
			char* Key = Scr_GetString(1);
			char* Data = Scr_GetString(2);

			if (HexAddress && Data)
			{
				auto HexAddressFixed = new char[strlen(HexAddress) + 2];
				auto HexDataFixed = new char[strlen(Data) + 2];

				HexStringToPaddedHexString(HexAddressFixed, HexAddress);
				HexStringToPaddedHexString(HexDataFixed, Data);

				size_t addressSize = strlen(HexAddressFixed) / 2;
				size_t dataSize = strlen(HexDataFixed) / 2;

				auto offset = HexStringToInt32(HexAddressFixed, addressSize);
				if (*Key == 'b')
				{
					std::string buffer;
					buffer.resize(dataSize);
					HexStringToBuffer((char*)buffer.data(), HexDataFixed, dataSize);

					SetMemory(offset, (void*)buffer.data(), dataSize);
				}
				else if (*Key == 's')
				{
					SetMemory(offset, (void*)Data, strlen(Data));
				}
			}
		}
		else
			GScr_MapRestart->invoke();
	}

	detour* SpawnServer_Hook;
	void SV_SpawnServerHook(int controllerIndex, const char* server, int mapIsPreloaded, int savegame)
	{
		bool(*Com_SessionMode_IsZombiesGame)() = (bool(*)())0x82406578;

		if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
		{
			FILE* GSC_DATA;
			fopen_s(&GSC_DATA, "game:\\raw\\script.gsc", "rb");

			fseek(GSC_DATA, 0, SEEK_END);
			long lsize = ftell(GSC_DATA);
			fseek(GSC_DATA, 0, SEEK_SET);

			fread((char*)0x84000000, sizeof(char), lsize, GSC_DATA);

			const char* assetName;

			if (Com_SessionMode_IsZombiesGame())
			{
				assetName = "maps/mp/gametypes_zm/_clientids.gsc";
			}
			else
			{
				assetName = "maps/mp/gametypes/_clientids.gsc";
			}

			T6::ScriptParseTree* GSC = (T6::ScriptParseTree*)
				DB_FindXAssetHeader(T6::XAssetType::SCRIPTPARSETREE, assetName, true, -1);

			if (GSC)
			{

				GSC->buffer = (unsigned char*)0x84000000;
				GSC->size = lsize;
			}
			else
			{
				printf("Failed to find ScriptParseTree!\n");
			}

			fclose(GSC_DATA);
		}

		SpawnServer_Hook->invoke(controllerIndex, server, mapIsPreloaded, savegame);
	}
}
//BO2 DEV BUILD
namespace T6DEV
{
	detour* SpawnServer_Hook;
	void SV_SpawnServerHook(int controllerIndex, const char* server, int mapIsPreloaded, int savegame)
	{
		SpawnServer_Hook->invoke(controllerIndex, server, mapIsPreloaded, savegame);
	}

	detour* DB_FindXAssetHeader;

	void* DB_FindXAssetHeader_Hook(int Type, const char* Name, bool errorIfMissing, int waitTime)
	{
		static bool isInsideHook = false;

		if (isInsideHook)
		{
			return (void*)DB_FindXAssetHeader->invoke(Type, Name, errorIfMissing, waitTime);
		}

		isInsideHook = true;

		void* result = (void*)DB_FindXAssetHeader->invoke(Type, Name, errorIfMissing, waitTime);

		if (Type == 46 && result != nullptr || Type == 38 && result != nullptr)
		{
			static std::set<std::string> dumpedScripts;
			if (dumpedScripts.find(Name) == dumpedScripts.end())
			{
				TreyarchDumper(Name, (T6DEV::ScriptParseTree*)result);
				dumpedScripts.insert(Name);
			}
		}

		isInsideHook = false;

		return result;
	}
}
//BO1
namespace T5MP
{
	void CreateFilename(char* outBuffer, const char* filename)
	{
		const char basePath[] = "game:\\raw\\";

		int i = 0;
		while (basePath[i] != '\0' && i < 255)
		{
			outBuffer[i] = basePath[i];
			i++;
		}

		int j = 0;
		while (filename[j] != '\0' && (i + j) < 255)
		{
			if (filename[j] == '/')
				outBuffer[i + j] = '\\';
			else
				outBuffer[i + j] = filename[j];

			j++;
		}

		outBuffer[i + j] = '\0';
	}

	detour* Scr_ReadFile_FastFile;
	char* Scr_ReadFile_FastFile_f(scriptInstance_t inst, const char* filename)
	{
		RawFile* rawFile = DB_FindXAssetHeader(ASSET_TYPE_RAWFILE, filename, true, -1).rawfile;
		char RawFileBuffer[255] = { 0 };
		CreateFilename(RawFileBuffer, filename);

		if (FileExists(RawFileBuffer))
		{
			const char* fileExtension = Com_GetExtensionSubString(filename);
			if (!strcmp(fileExtension, ".gsc"))
			{
				HANDLE hFile = CreateFile(RawFileBuffer, GENERIC_READ, NULL, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
				if (hFile == INVALID_HANDLE_VALUE)
					return (char*)Scr_ReadFile_FastFile->invoke(inst, filename);

				DWORD FileLength = GetFileSize(hFile, NULL);
				DWORD BytesRead = 0;
				char* scriptBuffer = (char*)Hunk_AllocateTempMemoryHigh(FileLength + 1);
				memset(scriptBuffer, 0, FileLength + 1);

				ReadFile(hFile, scriptBuffer, FileLength, &BytesRead, NULL);
				CloseHandle(hFile);
				*(int*)((0x83E890F8) + (inst * 0x10)) = 0;

				return scriptBuffer;
				return 0;
			}
			else
			{
				*(int*)((0x83E890F8) + (inst * 0x10)) = 0;
				return rawFile->buffer;
			}
		}
		else
			return (char*)Scr_ReadFile_FastFile->invoke(inst, filename);
	}

	struct ChecksumEntry
	{
		const char* mapname;
		const char* gametype;
		unsigned int checksum;
		int programLen;
	};
	ChecksumEntry checksumTable[] = {
		{ "mp_array", "tdm", 0x3005DF05, 0x7E725 },
		{ "mp_array", "dm", 0x3E48D832, 0x7E5F1 },
		{ "mp_array", "ctf", 0xB389E6E7, 0x809FD },
		{ "mp_array", "dom", 0x4DC241B9, 0x805DD },
		{ "mp_array", "sab", 0x220F26B3, 0x7FD41 },
		{ "mp_array", "sd", 0xCB3D9BE4, 0x7FF8D },
		{ "mp_array", "koth", 0xBA9F141F, 0x7FFBD },
		{ "mp_array", "dem", 0xE345993E, 0x804ED },
		{ "mp_array", "oic", 0x3ADBE825, 0x7EAA5 },
		{ "mp_array", "hlnd", 0xB19409C6, 0x7E8CD },
		{ "mp_array", "gun", 0x20FCC30B, 0x7EAC1 },
		{ "mp_array", "shrp", 0x153ACDB0, 0x7F0F1 },
		{ "mp_cracked", "tdm", 0x3699A59A, 0x82996 },
		{ "mp_cracked", "dm", 0xBD7D75C7, 0x82862 },
		{ "mp_cracked", "sd", 0x19C13AE7, 0x8245A },
		{ "mp_cracked", "dom", 0x5910848E, 0x8484E },
		{ "mp_cracked", "koth", 0xE6D1DC82, 0x8422E },
		{ "mp_cracked", "dem", 0xF38B5A93, 0x8475E },
		{ "mp_cracked", "ctf", 0x2ED46B7C, 0x84C6E },
		{ "mp_cracked", "sab", 0xA1B02AC8, 0x83FB2 },
		{ "mp_cracked", "oic", 0x52248611, 0x7E64E },
		{ "mp_cracked", "hlnd", 0x9D52EDB2, 0x7E476 },
		{ "mp_cracked", "gun", 0xE381C4F7, 0x7E66A },
		{ "mp_cracked", "shrp", 0x759E2D9C, 0x7EC9A },
		{ "mp_crisis", "tdm", 0xC489B2BF, 0x7B83D },
		{ "mp_crisis", "dm", 0x23C4262C, 0x7B709 },
		{ "mp_crisis", "sd", 0x5BA8FC5E, 0x7D0A5 },
		{ "mp_crisis", "dom", 0xD2D7E73, 0x7D6F5 },
		{ "mp_crisis", "koth", 0xA230CC59, 0x7D0D5 },
		{ "mp_crisis", "dem", 0x2E5BAE38, 0x7D605 },
		{ "mp_crisis", "ctf", 0x3738E921, 0x7DB15 },
		{ "mp_crisis", "sab", 0x3E5ADFED, 0x7CE59 },
		{ "mp_crisis", "oic", 0xD62E63DF, 0x7BBBD },
		{ "mp_crisis", "hlnd", 0xD7A618C0, 0x7B9E5 },
		{ "mp_crisis", "gun", 0xEA755A45, 0x7BBD9 },
		{ "mp_crisis", "shrp", 0xEA25652A, 0x7C209 },
		{ "mp_firingrange", "tdm", 0x790C3B1, 0x79F78 },
		{ "mp_firingrange", "dm", 0x23B5285E, 0x79E44 },
		{ "mp_firingrange", "sd", 0x3F0F8710, 0x7B7E0 },
		{ "mp_firingrange", "dom", 0x62FFD465, 0x7BE30 },
		{ "mp_firingrange", "koth", 0xE9D6EFCB, 0x7B810 },
		{ "mp_firingrange", "dem", 0x1A02DB6A, 0x7BD40 },
		{ "mp_firingrange", "ctf", 0xFB1E2E93, 0x7C250 },
		{ "mp_firingrange", "sab", 0x9398805F, 0x7B594 },
		{ "mp_firingrange", "oic", 0x53657CD1, 0x7A2F8 },
		{ "mp_firingrange", "hlnd", 0x8FB857F2, 0x7A120 },
		{ "mp_firingrange", "gun", 0x7D7160B7, 0x7A314 },
		{ "mp_firingrange", "shrp", 0x98FCCADC, 0x7A944 },
		{ "mp_duga", "tdm", 0x78E076D4, 0x7F259 },
		{ "mp_duga", "dm", 0x9094C8C7, 0x7F125 },
		{ "mp_duga", "sd", 0xFDB33A55, 0x80AC1 },
		{ "mp_duga", "dom", 0x3C7A00A0, 0x81111 },
		{ "mp_duga", "koth", 0x3835CFFA, 0x80AF1 },
		{ "mp_duga", "dem", 0x11B9B33B, 0x81021 },
		{ "mp_duga", "ctf", 0xA85E5232, 0x81531 },
		{ "mp_duga", "sab", 0xE45435E6, 0x80875 },
		{ "mp_duga", "oic", 0xB0F881B4, 0x7F5D9 },
		{ "mp_duga", "hlnd", 0x23006FB3, 0x7F401 },
		{ "mp_duga", "gun", 0x85E3188E, 0x7F5F5 },
		{ "mp_duga", "shrp", 0x28CE6C09, 0x7FC25 },
		{ "mp_hanoi", "tdm", 0x25270207, 0x7ED68 },
		{ "mp_hanoi", "dm", 0xDB3083BA, 0x7EC34 },
		{ "mp_hanoi", "sd", 0x579466C8, 0x805D0 },
		{ "mp_hanoi", "dom", 0x78E7CAD3, 0x80C20 },
		{ "mp_hanoi", "koth", 0xC5D94AAD, 0x80600 },
		{ "mp_hanoi", "dem", 0x20CF7F2E, 0x80B30 },
		{ "mp_hanoi", "ctf", 0x248292E5, 0x81040 },
		{ "mp_hanoi", "sab", 0xFFA1799, 0x80384 },
		{ "mp_hanoi", "oic", 0x7744A4E7, 0x7F0E8 },
		{ "mp_hanoi", "hlnd", 0x26FD1A6, 0x7EF10 },
		{ "mp_hanoi", "gun", 0x56BE4C41, 0x7F104 },
		{ "mp_hanoi", "shrp", 0xC852B97C, 0x7F734 },
		{ "mp_cairo", "tdm", 0xD0C37436, 0x7D123 },
		{ "mp_cairo", "dm", 0x854B59E9, 0x7CFEF },
		{ "mp_cairo", "sd", 0xF757E4F7, 0x7E98B },
		{ "mp_cairo", "dom", 0xBB95CD02, 0x7EFDB },
		{ "mp_cairo", "koth", 0x473184DC, 0x7E9BB },
		{ "mp_cairo", "dem", 0x248BC55D, 0x7EEEB },
		{ "mp_cairo", "ctf", 0x794D6D14, 0x7F3FB },
		{ "mp_cairo", "sab", 0x7E5561C8, 0x7E73F },
		{ "mp_cairo", "oic", 0xF2C39716, 0x7D4A3 },
		{ "mp_cairo", "hlnd", 0xF599B7D5, 0x7D2CB },
		{ "mp_cairo", "gun", 0x2BC17670, 0x7D4BF },
		{ "mp_cairo", "shrp", 0x574EA7AB, 0x7DAEF },
		{ "mp_havoc", "tdm", 0x6D240475, 0x7B430 },
		{ "mp_havoc", "dm", 0x9F8C91E2, 0x7B2FC },
		{ "mp_havoc", "sd", 0x1B224C14, 0x7CC98 },
		{ "mp_havoc", "dom", 0xBDFC3829, 0x7D2E8 },
		{ "mp_havoc", "koth", 0xF3CD20F, 0x7CCC8 },
		{ "mp_havoc", "dem", 0x368731EE, 0x7D1F8 },
		{ "mp_havoc", "ctf", 0x3D907ED7, 0x7D708 },
		{ "mp_havoc", "sab", 0x3EA30DA3, 0x7CA4C },
		{ "mp_havoc", "oic", 0xC3F2F595, 0x7B7B0 },
		{ "mp_havoc", "hlnd", 0x3228AC76, 0x7B5D8 },
		{ "mp_havoc", "gun", 0x33E837FB, 0x7B7CC },
		{ "mp_havoc", "shrp", 0x6CF34CE0, 0x7BDFC },
		{ "mp_cosmodrome", "tdm", 0x3CC86166, 0x7F65C },
		{ "mp_cosmodrome", "dm", 0x372AA213, 0x7F528 },
		{ "mp_cosmodrome", "sd", 0x98E2D8C5, 0x80EC4 },
		{ "mp_cosmodrome", "dom", 0x6996E21A, 0x81514 },
		{ "mp_cosmodrome", "koth", 0x5D3B4580, 0x80EF4 },
		{ "mp_cosmodrome", "dem", 0x7315E51F, 0x81424 },
		{ "mp_cosmodrome", "ctf", 0x9029E448, 0x81934 },
		{ "mp_cosmodrome", "sab", 0x43C2C614, 0x80C78 },
		{ "mp_cosmodrome", "oic", 0x52A29A86, 0x7F9DC },
		{ "mp_cosmodrome", "hlnd", 0x16A7C1A7, 0x7F804 },
		{ "mp_cosmodrome", "gun", 0xE341C66C, 0x7F9F8 },
		{ "mp_cosmodrome", "shrp", 0x8EC6AC91, 0x80028 },
		{ "mp_nuked", "tdm", 0xB2EA9189, 0x7985B },
		{ "mp_nuked", "dm", 0xEBDF9B6, 0x79727 },
		{ "mp_nuked", "sd", 0x85166368, 0x7B0C3 },
		{ "mp_nuked", "dom", 0x6952B03D, 0x7B713 },
		{ "mp_nuked", "koth", 0x5AA2E4A3, 0x7B0F3 },
		{ "mp_nuked", "dem", 0x7383EC2, 0x7B623 },
		{ "mp_nuked", "ctf", 0x84884F6B, 0x7BB33 },
		{ "mp_nuked", "sab", 0xCC1D5337, 0x7AE77 },
		{ "mp_nuked", "oic", 0x84D4FAA9, 0x79BDB },
		{ "mp_nuked", "hlnd", 0x2CE8874A, 0x79A03 },
		{ "mp_nuked", "gun", 0xE486B78F, 0x79BF7 },
		{ "mp_nuked", "shrp", 0x2A895934, 0x7A227 },
		{ "mp_radiation", "tdm", 0x451857AD, 0x80111 },
		{ "mp_radiation", "dm", 0xD1BF28DA, 0x7FFDD },
		{ "mp_radiation", "sd", 0x9DB6DC8C, 0x81979 },
		{ "mp_radiation", "dom", 0xA3F41A61, 0x81FC9 },
		{ "mp_radiation", "koth", 0x56933CC7, 0x819A9 },
		{ "mp_radiation", "dem", 0x72EE89E6, 0x81ED9 },
		{ "mp_radiation", "ctf", 0xA669CF8F, 0x823E9 },
		{ "mp_radiation", "sab", 0x185BAF5B, 0x8172D },
		{ "mp_radiation", "oic", 0x312D60CD, 0x80491 },
		{ "mp_radiation", "hlnd", 0x242ABA6E, 0x802B9 },
		{ "mp_radiation", "gun", 0xE3EC8BB3, 0x804AD },
		{ "mp_radiation", "shrp", 0xDC10AE58, 0x80ADD },
		{ "mp_mountain", "tdm", 0x9063C2EE, 0x7C1A9 },
		{ "mp_mountain", "dm", 0x9EC645E1, 0x7C075 },
		{ "mp_mountain", "sd", 0x2421516F, 0x7DA11 },
		{ "mp_mountain", "dom", 0x220C10BA, 0x7E061 },
		{ "mp_mountain", "koth", 0xF32F3E14, 0x7DA41 },
		{ "mp_mountain", "dem", 0xD6EB2C55, 0x7DF71 },
		{ "mp_mountain", "ctf", 0x655E284C, 0x7E481 },
		{ "mp_mountain", "sab", 0x7E59C800, 0x7D7C5 },
		{ "mp_mountain", "oic", 0xAB2B6DCE, 0x7C529 },
		{ "mp_mountain", "hlnd", 0x564910CD, 0x7C351 },
		{ "mp_mountain", "gun", 0x57EFE2A8, 0x7C545 },
		{ "mp_mountain", "shrp", 0x121C3F23, 0x7CB75 },
		{ "mp_villa", "tdm", 0xEBA41CD3, 0x7B351 },
		{ "mp_villa", "dm", 0x8CAB7246, 0x7B21D },
		{ "mp_villa", "sd", 0xE9EFEED4, 0x7CBB9 },
		{ "mp_villa", "dom", 0xC8C6B49F, 0x7D209 },
		{ "mp_villa", "koth", 0x72B39CF9, 0x7CBE9 },
		{ "mp_villa", "dem", 0xF46CEEBA, 0x7D119 },
		{ "mp_villa", "ctf", 0x201A4B31, 0x7D629 },
		{ "mp_villa", "sab", 0x8E9AE0E5, 0x7C96D },
		{ "mp_villa", "oic", 0xD451D7B3, 0x7B6D1 },
		{ "mp_villa", "hlnd", 0x454E7732, 0x7B4F9 },
		{ "mp_villa", "gun", 0x1C9A478D, 0x7B6ED },
		{ "mp_villa", "shrp", 0xC00D288, 0x7BD1D },
		{ "mp_villa", "tdm", 0xEBA41CD3, 0x7B351 },
		{ "mp_villa", "dm", 0x8CAB7246, 0x7B21D },
		{ "mp_villa", "sd", 0xE9EFEED4, 0x7CBB9 },
		{ "mp_villa", "dom", 0xC8C6B49F, 0x7D209 },
		{ "mp_villa", "koth", 0x72B39CF9, 0x7CBE9 },
		{ "mp_villa", "dem", 0xF46CEEBA, 0x7D119 },
		{ "mp_villa", "ctf", 0x201A4B31, 0x7D629 },
		{ "mp_villa", "sab", 0x8E9AE0E5, 0x7C96D },
		{ "mp_villa", "oic", 0xD451D7B3, 0x7B6D1 },
		{ "mp_villa", "hlnd", 0x454E7732, 0x7B4F9 },
		{ "mp_villa", "gun", 0x1C9A478D, 0x7B6ED },
		{ "mp_villa", "shrp", 0xC00D288, 0x7BD1D },
		{ "mp_russianbase", "tdm", 0x77644968, 0x7D779 },
		{ "mp_russianbase", "dm", 0x436D2695, 0x7D645 },
		{ "mp_russianbase", "sd", 0xC97D9247, 0x7EFE1 },
		{ "mp_russianbase", "dom", 0xBE503C1C, 0x7F631 },
		{ "mp_russianbase", "koth", 0xF1684682, 0x7F011 },
		{ "mp_russianbase", "dem", 0xB08D57A1, 0x7F541 },
		{ "mp_russianbase", "ctf", 0xC191B94A, 0x7FA51 },
		{ "mp_russianbase", "sab", 0xDD496916, 0x7ED95 },
		{ "mp_russianbase", "oic", 0x564CD288, 0x7DAF9 },
		{ "mp_russianbase", "hlnd", 0xB1B56829, 0x7D921 },
		{ "mp_russianbase", "gun", 0xD442E56E, 0x7DB15 },
		{ "mp_russianbase", "shrp", 0x69553413, 0x7E145 },
		{ "mp_berlinwall2", "tdm", 0xC585FA74, 0x7EE35 },
		{ "mp_berlinwall2", "dm", 0xF275CEE1, 0x7ED01 },
		{ "mp_berlinwall2", "sd", 0x74401F13, 0x8069D },
		{ "mp_berlinwall2", "dom", 0xAC754A28, 0x80CED },
		{ "mp_berlinwall2", "koth", 0xB605960E, 0x806CD },
		{ "mp_berlinwall2", "dem", 0x491492ED, 0x80BFD },
		{ "mp_berlinwall2", "ctf", 0x1F779AD6, 0x8110D },
		{ "mp_berlinwall2", "sab", 0x7E3A8DA2, 0x80451 },
		{ "mp_berlinwall2", "oic", 0x53884B94, 0x7F1B5 },
		{ "mp_berlinwall2", "hlnd", 0x647DA575, 0x7EFDD },
		{ "mp_berlinwall2", "gun", 0x4F46BFFA, 0x7F1D1 },
		{ "mp_berlinwall2", "shrp", 0x251783DF, 0x7F801 },
		{ "mp_discovery", "tdm", 0xBCE10E82, 0x7F78B },
		{ "mp_discovery", "dm", 0xC10ECBEF, 0x7F657 },
		{ "mp_discovery", "sd", 0xE2596621, 0x80FF3 },
		{ "mp_discovery", "dom", 0xDCEE0236, 0x81643 },
		{ "mp_discovery", "koth", 0x88583C1C, 0x81023 },
		{ "mp_discovery", "dem", 0x6898ABFB, 0x81553 },
		{ "mp_discovery", "ctf", 0xB13F68E4, 0x81A63 },
		{ "mp_discovery", "sab", 0x14F537B0, 0x80DA7 },
		{ "mp_discovery", "oic", 0xE21DFFA2, 0x7FB0B },
		{ "mp_discovery", "hlnd", 0x46F1A683, 0x7F933 },
		{ "mp_discovery", "gun", 0x7B4E208, 0x7FB27 },
		{ "mp_discovery", "shrp", 0x7ADA6ED, 0x80157 },
		{ "mp_kowloon", "tdm", 0xE38B2911, 0x83EEF },
		{ "mp_kowloon", "dm", 0xFE640F04, 0x83DBB },
		{ "mp_kowloon", "sd", 0x9B5A0892, 0x85757 },
		{ "mp_kowloon", "dom", 0x4EEF02DD, 0x85DA7 },
		{ "mp_kowloon", "koth", 0x157CAA37, 0x85787 },
		{ "mp_kowloon", "dem", 0x1AF5A978, 0x85CB7 },
		{ "mp_kowloon", "ctf", 0x79934C6F, 0x861C7 },
		{ "mp_kowloon", "sab", 0x9CB8E023, 0x8550B },
		{ "mp_kowloon", "oic", 0x793B3F1, 0x8426F },
		{ "mp_kowloon", "hlnd", 0xF90985F0, 0x84097 },
		{ "mp_kowloon", "gun", 0xC82222CB, 0x8428B },
		{ "mp_kowloon", "shrp", 0xAE2CEA46, 0x848BB },
		{ "mp_stadium", "tdm", 0x8BBBAAD9, 0x7C551 },
		{ "mp_stadium", "dm", 0x4008B5CC, 0x7C41D },
		{ "mp_stadium", "sd", 0x1432915A, 0x7DDB9 },
		{ "mp_stadium", "dom", 0xD5BE18A5, 0x7E409 },
		{ "mp_stadium", "koth", 0x22EA35FF, 0x7DDE9 },
		{ "mp_stadium", "dem", 0x7D097C40, 0x7E319 },
		{ "mp_stadium", "ctf", 0x8CF46037, 0x7E829 },
		{ "mp_stadium", "sab", 0x5EB9DFEB, 0x7DB6D },
		{ "mp_stadium", "oic", 0x20A055B9, 0x7C8D1 },
		{ "mp_stadium", "hlnd", 0x7B88A0B8, 0x7C6F9 },
		{ "mp_stadium", "gun", 0x4381BA93, 0x7C8ED },
		{ "mp_stadium", "shrp", 0x13C75F0E, 0x7CF1D },
		{ "mp_gridlock", "tdm", 0xA725F766, 0x7F02A },
		{ "mp_gridlock", "dm", 0xA4A5893, 0x7EEF6 },
		{ "mp_gridlock", "sd", 0x58CCAC45, 0x80892 },
		{ "mp_gridlock", "dom", 0xAC57FA1A, 0x80EE2 },
		{ "mp_gridlock", "koth", 0xBF97FC80, 0x808C2 },
		{ "mp_gridlock", "dem", 0x52EF799F, 0x80DF2 },
		{ "mp_gridlock", "ctf", 0x5CD90F48, 0x81302 },
		{ "mp_gridlock", "sab", 0x1CFCAF14, 0x80646 },
		{ "mp_gridlock", "oic", 0xA9450086, 0x7F3AA },
		{ "mp_gridlock", "hlnd", 0xD4822A27, 0x7F1D2 },
		{ "mp_gridlock", "gun", 0x520D0B6C, 0x7F3C6 },
		{ "mp_gridlock", "shrp", 0x23F83E11, 0x7F9F6 },
		{ "mp_hotel", "tdm", 0x529A90A9, 0x826A3 },
		{ "mp_hotel", "dm", 0xC329615C, 0x8256F },
		{ "mp_hotel", "sd", 0x2C3BAA6A, 0x83F0B },
		{ "mp_hotel", "dom", 0xFA1A9575, 0x8455B },
		{ "mp_hotel", "koth", 0x5A5DB74F, 0x83F3B },
		{ "mp_hotel", "dem", 0xD99A60D0, 0x8446B },
		{ "mp_hotel", "ctf", 0x30AC9787, 0x8497B },
		{ "mp_hotel", "sab", 0x8910603B, 0x83CBF },
		{ "mp_hotel", "oic", 0x65B89389, 0x82A23 },
		{ "mp_hotel", "hlnd", 0x76F8B48, 0x8284B },
		{ "mp_hotel", "gun", 0x7AD15CE3, 0x82A3F },
		{ "mp_hotel", "shrp", 0x6F0C411E, 0x8306F },
		{ "mp_outskirts", "tdm", 0xAF86F6E3, 0x81AB1 },
		{ "mp_outskirts", "dm", 0xBD180B10, 0x8197D },
		{ "mp_outskirts", "sd", 0x593B6CC2, 0x83319 },
		{ "mp_outskirts", "dom", 0x8B2DC597, 0x83969 },
		{ "mp_outskirts", "koth", 0x8357A1FD, 0x83349 },
		{ "mp_outskirts", "dem", 0xED4CA01C, 0x83879 },
		{ "mp_outskirts", "ctf", 0x8CD8ECC5, 0x83D89 },
		{ "mp_outskirts", "sab", 0xB8554091, 0x830CD },
		{ "mp_outskirts", "oic", 0x2D28E003, 0x81E31 },
		{ "mp_outskirts", "hlnd", 0xE669C8A4, 0x81C59 },
		{ "mp_outskirts", "gun", 0xB68244E9, 0x81E4D },
		{ "mp_outskirts", "shrp", 0x548DB28E, 0x8247D },
		{ "mp_zoo", "tdm", 0xE1E90FFB, 0x7D9E9 },
		{ "mp_zoo", "dm", 0x8F8BC42E, 0x7D8B5 },
		{ "mp_zoo", "sd", 0xF846D83C, 0x7F251 },
		{ "mp_zoo", "dom", 0x8135A2C7, 0x7F8A1 },
		{ "mp_zoo", "koth", 0x9DF01DA1, 0x7F281 },
		{ "mp_zoo", "dem", 0xF7BDD5A2, 0x7F7B1 },
		{ "mp_zoo", "ctf", 0x190829D9, 0x7FCC1 },
		{ "mp_zoo", "sab", 0x4AA3248D, 0x7F005 },
		{ "mp_zoo", "oic", 0x2B08C2DB, 0x7DD69 },
		{ "mp_zoo", "hlnd", 0xA3E0CC1A, 0x7DB91 },
		{ "mp_zoo", "gun", 0x8CF5A535, 0x7DD85 },
		{ "mp_zoo", "shrp", 0xF379A0F0, 0x7E3B5 },
		{ "mp_zoo", "tdm", 0xE1E90FFB, 0x7D9E9 },
		{ "mp_zoo", "dm", 0x8F8BC42E, 0x7D8B5 },
		{ "mp_zoo", "sd", 0xF846D83C, 0x7F251 },
		{ "mp_zoo", "dom", 0x8135A2C7, 0x7F8A1 },
		{ "mp_zoo", "koth", 0x9DF01DA1, 0x7F281 },
		{ "mp_zoo", "dem", 0xF7BDD5A2, 0x7F7B1 },
		{ "mp_zoo", "ctf", 0x190829D9, 0x7FCC1 },
		{ "mp_zoo", "sab", 0x4AA3248D, 0x7F005 },
		{ "mp_zoo", "oic", 0x2B08C2DB, 0x7DD69 },
		{ "mp_zoo", "hlnd", 0xA3E0CC1A, 0x7DB91 },
		{ "mp_zoo", "gun", 0x8CF5A535, 0x7DD85 },
		{ "mp_zoo", "shrp", 0xF379A0F0, 0x7E3B5 },
		{ "mp_drivein", "tdm", 0xC5E69C8, 0x7F96A },
		{ "mp_drivein", "dm", 0x532D193B, 0x7F836 },
		{ "mp_drivein", "sd", 0x7BBAF9C9, 0x811D2 },
		{ "mp_drivein", "dom", 0xCF9A6994, 0x81822 },
		{ "mp_drivein", "koth", 0x8E421DEE, 0x81202 },
		{ "mp_drivein", "dem", 0xF8DCADAF, 0x81732 },
		{ "mp_drivein", "ctf", 0x7C565C26, 0x81C42 },
		{ "mp_drivein", "sab", 0xDE8289DA, 0x80F86 },
		{ "mp_drivein", "oic", 0x7B3E64A8, 0x7FCEA },
		{ "mp_drivein", "hlnd", 0xCD674627, 0x7FB12 },
		{ "mp_drivein", "gun", 0xCCD2A082, 0x7FD06 },
		{ "mp_drivein", "shrp", 0x835B757D, 0x80336 },
		{ "mp_area51", "tdm", 0x4C0F1D5C, 0x82334 },
		{ "mp_area51", "dm", 0xE209814F, 0x82200 },
		{ "mp_area51", "sd", 0xB85B06DD, 0x83B9C },
		{ "mp_area51", "dom", 0xAA8CEF28, 0x841EC },
		{ "mp_area51", "koth", 0x4BD81A82, 0x83BCC },
		{ "mp_area51", "dem", 0xBA8BA3C3, 0x840FC },
		{ "mp_area51", "ctf", 0x80B4ECBA, 0x8460C },
		{ "mp_area51", "sab", 0xA07886E, 0x83950 },
		{ "mp_area51", "oic", 0x344683C, 0x826B4 },
		{ "mp_area51", "hlnd", 0x722C303B, 0x824DC },
		{ "mp_area51", "gun", 0xD55B5B16, 0x826D0 },
		{ "mp_area51", "shrp", 0x1266F091, 0x82D00 },
		{ "mp_golfcourse", "tdm", 0x87FC8839, 0x7B40C },
		{ "mp_golfcourse", "dm", 0xC123E066, 0x7B2D8 },
		{ "mp_golfcourse", "sd", 0x46A8AA18, 0x7CC74 },
		{ "mp_golfcourse", "dom", 0x185466ED, 0x7D2C4 },
		{ "mp_golfcourse", "koth", 0x4500BB53, 0x7CCA4 },
		{ "mp_golfcourse", "dem", 0x5E026572, 0x7D1D4 },
		{ "mp_golfcourse", "ctf", 0xA657A61B, 0x7D6E4 },
		{ "mp_golfcourse", "sab", 0xE234E9E7, 0x7CA28 },
		{ "mp_golfcourse", "oic", 0xE84CF159, 0x7B78C },
		{ "mp_golfcourse", "hlnd", 0x97582DFA, 0x7B5B4 },
		{ "mp_golfcourse", "gun", 0xADB2CE3F, 0x7B7A8 },
		{ "mp_golfcourse", "shrp", 0x38C3DFE4, 0x7BDD8 },
		{ "mp_silo", "tdm", 0x81DBBBF5, 0x7DA08 },
		{ "mp_silo", "dm", 0x689B9728, 0x7D8D4 },
		{ "mp_silo", "sd", 0x86D00136, 0x7F270 },
		{ "mp_silo", "dom", 0xAED6EAC1, 0x7F8C0 },
		{ "mp_silo", "koth", 0x573D579B, 0x7F2A0 },
		{ "mp_silo", "dem", 0xD4024C9C, 0x7F7D0 },
		{ "mp_silo", "ctf", 0xD806BBD3, 0x7FCE0 },
		{ "mp_silo", "sab", 0xCB2A9A87, 0x7F024 },
		{ "mp_silo", "oic", 0x41BACED5, 0x7DD88 },
		{ "mp_silo", "hlnd", 0xFD67DB14, 0x7DBB0 },
		{ "mp_silo", "gun", 0xBA7D232F, 0x7DDA4 },
		{ "mp_silo", "shrp", 0x61A1ADEA, 0x7E3D4 },
	};
	ChecksumEntry* FindChecksum(const char* map, const char* gametype)
	{
		for (int i = 0; i < sizeof(checksumTable) / sizeof(ChecksumEntry); i++)
		{
			if (!strcmp(checksumTable[i].mapname, map) && !strcmp(checksumTable[i].gametype, gametype))
			{
				return &checksumTable[i];
			}
		}
		return NULL;
	}

	detour* Scr_GetChecksum;
	void Scr_GetChecksum_f(int* checksum, scriptInstance_t inst)
	{
		dvar_s* g_gametype = Dvar_FindVar("g_gametype");
		dvar_s* ui_mapname = Dvar_FindVar("ui_mapname");
		ChecksumEntry* Entry = FindChecksum(ui_mapname->current.string, g_gametype->current.string);

		if (Entry)
		{
			*checksum = Entry->checksum;
			checksum[1] = Entry->programLen;
		}
		else
		{
			Scr_GetChecksum->invoke(checksum, inst);
		}
	}
}
namespace T5SP
{
	void CreateFilename(char* outBuffer, const char* filename)
	{
		const char basePath[] = "game:\\raw\\";

		int i = 0;
		while (basePath[i] != '\0' && i < 255)
		{
			outBuffer[i] = basePath[i];
			i++;
		}

		int j = 0;
		while (filename[j] != '\0' && (i + j) < 255)
		{
			if (filename[j] == '/')
				outBuffer[i + j] = '\\';
			else
				outBuffer[i + j] = filename[j];

			j++;
		}

		outBuffer[i + j] = '\0';
	}

	detour* Scr_ReadFile_FastFile;
	char* Scr_ReadFile_FastFile_f(scriptInstance_t inst, const char* filename)
	{
		RawFile* rawFile = DB_FindXAssetHeader(ASSET_TYPE_RAWFILE, filename, true, -1).rawfile;
		char RawFileBuffer[255] = { 0 };
		CreateFilename(RawFileBuffer, filename);

		if (FileExists(RawFileBuffer))
		{
			const char* fileExtension = Com_GetExtensionSubString(filename);
			if (!strcmp(fileExtension, ".gsc") || !strcmp(fileExtension, ".csc"))
			{
				HANDLE hFile = CreateFile(RawFileBuffer, GENERIC_READ, NULL, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
				if (hFile == INVALID_HANDLE_VALUE)
					return (char*)Scr_ReadFile_FastFile->invoke(inst, filename);

				DWORD FileLength = GetFileSize(hFile, NULL);
				DWORD BytesRead = 0;
				char* scriptBuffer = (char*)Hunk_AllocateTempMemoryHigh(FileLength + 1);
				memset(scriptBuffer, 0, FileLength + 1);

				ReadFile(hFile, scriptBuffer, FileLength, &BytesRead, NULL);
				CloseHandle(hFile);
				*(int*)((0x839AEEF8) + (inst * 0x10)) = 0;
				return scriptBuffer;
				return 0;
			}
			else
			{
				*(int*)((0x839AEEF8) + (inst * 0x10)) = 0;
				return rawFile->buffer;
			}
		}
		else
			return (char*)Scr_ReadFile_FastFile->invoke(inst, filename);
	}

	struct ChecksumEntry
	{
		const char* mapname;
		const char* gametype;
		unsigned int checksum;
		int programLen;
	};
	ChecksumEntry checksumTableCOOP[] = {
		{ "zombie_theater", "zom", 0x7112B77, 0xAEC07 },
		{ "zombie_pentagon", "zom", 0x4189326F, 0xB8D53 },
		{ "zombietron", "zom", 0xD11281E6, 0x85DEF },
		{ "zombie_cod5_prototype", "zom", 0xF58FD825, 0xAB933 },
		{ "zombie_cod5_asylum", "zom", 0xCD1F5B37, 0xAB32E },
		{ "zombie_cod5_sumpf", "zom", 0xC63D19EF, 0xAF39A },
		{ "zombie_cod5_factory", "zom", 0x1DF0415F, 0xADEC2 },
		{ "zombie_cosmodrome", "zom", 0xFB80507B, 0xB6C9E },
		{ "zombie_coast", "zom", 0x9E79CE21, 0xBD166 },
		{ "zombie_temple", "zom", 0xD37A5899, 0xD46BF },
		{ "zombie_moon", "zom", 0xA5AB275F, 0xC77D2 }
	};
	ChecksumEntry* FindChecksumCOOP(const char* map, const char* gametype)
	{
		for (int i = 0; i < sizeof(checksumTableCOOP) / sizeof(ChecksumEntry); i++)
		{
			if (!strcmp(checksumTableCOOP[i].mapname, map) && !strcmp(checksumTableCOOP[i].gametype, gametype))
			{
				return &checksumTableCOOP[i];
			}
		}
		return NULL;
	}

	detour* Scr_GetChecksum;
	void Scr_GetChecksum_f(int* checksum, scriptInstance_t inst)
	{
		dvar_s* g_gametype = Dvar_FindVar("g_gametype");
		dvar_s* ui_mapname = Dvar_FindVar("ui_mapname");
		ChecksumEntry* EntryCOOP = FindChecksumCOOP(ui_mapname->current.string, g_gametype->current.string);

		if (!Dvar_FindVar("splitscreen")->current.enabled)
		{
			if (EntryCOOP)
			{
				*checksum = EntryCOOP->checksum;
				checksum[1] = EntryCOOP->programLen;
			}
			else
			{
				Scr_GetChecksum->invoke(checksum, inst);
			}
		}
	}
}
//MW2
namespace IW4MP
{

}
namespace IW4SP
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
//COD2
namespace IW2SP
{
	static const int RAWFILE_TYPE = 23;
	detour* DB_FindXAssetHeader_det;

	RawFile* __cdecl DB_FindXAssetHeader_Hook(int type, const char* name, int allowCreateDefault)
	{
		RawFile* rf = (RawFile*)DB_FindXAssetHeader_det->invoke(type, name, allowCreateDefault);
		if (type != RAWFILE_TYPE || !rf || !name)
			return rf;

		if (std::strcmp(name, "maps/_load.gsc") != 0)
			return rf;

		const char* srcPath = "game:\\raw\\SPscript.gsc";
		if (!FileExists((PCHAR)srcPath))
			return rf;

		std::ifstream script(srcPath, std::ios::binary);
		std::vector<char> data((std::istreambuf_iterator<char>(script)),
			std::istreambuf_iterator<char>());

		if (data.empty())
			return rf;

		if (data.back() != '\0')
			data.push_back('\0');

		char* const dest = reinterpret_cast<char*>(0x83200000);
		const size_t bytes = data.size();

		std::memcpy(dest, data.data(), bytes);

		rf->len = static_cast<int>(bytes - 1);
		rf->Buffer = dest;
		return rf;
	}
}
namespace IW2MP
{
	typedef int(__cdecl* G_DObjGetWorldTagMatrix_t)(void* ent, unsigned int tagName, float* outMat);
	static G_DObjGetWorldTagMatrix_t G_DObjGetWorldTagMatrix = (G_DObjGetWorldTagMatrix_t)0x823A3D40;

	typedef unsigned int(__cdecl* Scr_GetConstLowercaseString_t)(unsigned int);
	static Scr_GetConstLowercaseString_t Scr_GetConstLowercaseString = (Scr_GetConstLowercaseString_t)0x82344878;

	typedef void(__cdecl* Scr_ClearOutParams_t)(void);
	static Scr_ClearOutParams_t Scr_ClearOutParams = (Scr_ClearOutParams_t)0x82346520;

	typedef int(__cdecl* Scr_AllocVector_t)(float*);
	static Scr_AllocVector_t Scr_AllocVector = (Scr_AllocVector_t)0x8234D7C8;

	typedef int(__cdecl* G_DObjGetWorldTagPos_t)(int ent, unsigned int tagName, float* outOrg);
	static G_DObjGetWorldTagPos_t G_DObjGetWorldTagPos = (G_DObjGetWorldTagPos_t)0x823C7BE0;

	typedef void(__cdecl* Scr_AddConstString_t)(unsigned short);
	static Scr_AddConstString_t Scr_AddConstString = (Scr_AddConstString_t)0x82346648;

	typedef float(__cdecl* Scr_GetFloat_t)(unsigned int);
	static Scr_GetFloat_t Scr_GetFloat = (Scr_GetFloat_t)0x82343160;

	typedef int(__cdecl* Scr_GetConstString_t)(unsigned int);
	static Scr_GetConstString_t Scr_GetConstString = (Scr_GetConstString_t)0x82343090;

	typedef int(__cdecl* G_DObjGetWorldTagMat_t)(int ent, unsigned int tagName, float* out);
	static G_DObjGetWorldTagMat_t G_DObjGetWorldTagMat = (G_DObjGetWorldTagMat_t)0x823C7C50;

	typedef unsigned int(__fastcall* Scr_GetVector_t)(unsigned int index, float* out);
	static Scr_GetVector_t Scr_GetVector = (Scr_GetVector_t)0x82342FB0;

	typedef int(__fastcall* G_AddPredictableEvent_t)(int ent, int event, unsigned char parm);
	static G_AddPredictableEvent_t G_AddPredictableEvent = (G_AddPredictableEvent_t)0x823C5DB0;

	#define SCR_STACK (*(unsigned int**)0x84473990)

	static void Scr_AddVector(float* v)
	{
		Scr_ClearOutParams();
		unsigned int* sp = SCR_STACK;
		sp[1] = 4;
		sp[0] = Scr_AllocVector(v);
	}

	static void Scr_AddUndefined(void)
	{
		Scr_ClearOutParams();
		SCR_STACK[1] = 0;
	}

	static void Scr_AddInt(int v)
	{
		Scr_ClearOutParams();
		*((int*)*(void**)0x84473990 + 1) = 6;
		*(int*)*(void**)0x84473990 = v;
	}

	void __cdecl GSC_FindContents(void)
	{
		int ent = 0x83676880 + 560 * 0;
		char msg[128];
		for (int off = 240; off < 320; off += 4) {
			_snprintf(msg, sizeof(msg), "+%d: %08X\n", off, *(unsigned int*)(ent + off));
			DbgPrint(msg);
		}
	}

	void __cdecl GSC_DumpConfigstrings(void)
	{
		int start = (int)Scr_GetFloat(0);
		int count = (int)Scr_GetFloat(1);
		if (start < 0 || start > 2048) return;
		if (count < 1 || start + count > 2048) count = 2048 - start;

		char** cs = (char**)0x844B8198;
		char msg[160];

		for (int i = start; i < start + count; i++)
			if (cs[i] && *cs[i]) {
				_snprintf(msg, sizeof(msg), "%d: %s\n", i, cs[i]);
				msg[sizeof(msg) - 1] = 0;
				DbgPrint(msg);
			}
	}

	#pragma region Foreach

	#define VAR_NODES ((unsigned short*)0x8432AF00)
	#define NODE(i)   ((char*)VAR_NODES + (i) * 16)
	static void AddObjectRef(int obj)
	{
		unsigned short* rc = (unsigned short*)(NODE(obj) + 4);
		(*rc)++;
	}
	static int NodeValid(int n) { return n > 0 && n < 0x10000; }
	static unsigned int NodeKeyRaw(int n) { return (unsigned int)(*(int*)(NODE(n) + 8)) >> 8; }
	static int  NodeKeyIsInt(int n) { return (NodeKeyRaw(n) & 0x800000) != 0; }
	static int  NodeKeyInt(int n) { return NodeKeyRaw(n) & 0x7FFFFF; }
	static int  NodeKeyStr(int n) { return NodeKeyRaw(n); }
	static void PushKey(int n)
	{
		unsigned int raw = NodeKeyRaw(n);
		if (raw & 0x800000)      Scr_AddInt(raw & 0x7FFFFF);
		else if (raw < 0x1000)   Scr_AddInt(raw);
		else                     Scr_AddConstString(raw);
	}
	static int Node_FirstChild(int obj)
	{
		if (!NodeValid(obj)) return 0;
		int c = *(int*)(NODE(obj) + 0) & 0xFFFF;
		return NodeValid(c) ? c : 0;
	}
	static int Node_Next(int n)
	{
		if (!NodeValid(n)) return 0;
		int nx = *(int*)(NODE(n) + 0) & 0xFFFF;
		return NodeValid(nx) ? nx : 0;
	}
	static int NodeKey(int n) { return *(int*)(NODE(n) + 8) >> 8; }
	static int Scr_GetObject(unsigned int index)
	{
		if (index >= *(unsigned int*)0x8447399C) return 0;
		int* p = (int*)((char*)*(void**)0x84473990 - 8 * index);
		if (p[1] != 1) return 0;
		return p[0];
	}
	void __cdecl GSC_GetFirstArrayKey(void)
	{
		char msg[128];
		int obj = Scr_GetObject(0);
		if (!obj || obj >= 0x10000) { Scr_AddUndefined(); return; }

		int c = Node_FirstChild(obj);

		if (!c || c == obj) { Scr_AddUndefined(); return; }
		PushKey(c);
	}
	void __cdecl GSC_GetNextArrayKey(void)
	{
		char msg[192];
		int* base = (int*)*(void**)0x84473990;
		int* pArr = base;
		int* pKey = base - 2;

		if (pArr[1] != 1) { Scr_AddUndefined(); return; }
		int obj = pArr[0];
		if (!NodeValid(obj)) { Scr_AddUndefined(); return; }

		//AddObjectRef(obj);

		int kType = pKey[1], kVal = pKey[0];
		unsigned int wantA, wantB;
		if (kType == 6) {
			wantA = 0x800000 | ((unsigned int)kVal & 0x7FFFFF);
			wantB = (unsigned int)kVal;
		}
		else if (kType == 2) {
			wantA = (unsigned int)kVal;
			wantB = (unsigned int)kVal;
		}
		else {
			Scr_AddUndefined();
			return;
		}

		int c = Node_FirstChild(obj), guard = 0;
		while (c && c != obj && ++guard < 4096)
		{
			unsigned int raw = NodeKeyRaw(c);
			if (raw == wantA || raw == wantB)
			{
				int nx = Node_Next(c);
				if (!nx || nx == obj) {
					Scr_AddUndefined(); 
					return;
				}
				PushKey(nx);
				return;
			}
			c = Node_Next(c);
		}

		Scr_AddUndefined();
	}
	static bool IsIdentChar(char c)
	{
		return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
	}
	static bool IsSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
	static size_t FindMatchingBrace(const std::string& s, size_t openPos)
	{
		int depth = 0;
		for (size_t i = openPos; i < s.size(); i++)
		{
			char c = s[i];
			if (c == '"') 
			{
				i++;
				while (i < s.size() && s[i] != '"') { if (s[i] == '\\') i++; i++; }
				continue;
			}
			if (c == '/' && i + 1 < s.size() && s[i + 1] == '/') 
			{
				while (i < s.size() && s[i] != '\n') i++;
				continue;
			}
			if (c == '/' && i + 1 < s.size() && s[i + 1] == '*') 
			{
				i += 2;
				while (i + 1 < s.size() && !(s[i] == '*' && s[i + 1] == '/')) i++;
				i++;
				continue;
			}
			if (c == '{') depth++;
			else if (c == '}') { if (--depth == 0) return i;
			}
		}
		return std::string::npos;
	}
	static size_t FindMatchingParen(const std::string& s, size_t openPos)
	{
		int depth = 0;
		for (size_t i = openPos; i < s.size(); i++)
		{
			char c = s[i];
			if (c == '"') { i++; while (i < s.size() && s[i] != '"') { if (s[i] == '\\') i++; i++; } continue; }
			if (c == '(') depth++;
			else if (c == ')') { if (--depth == 0) return i; }
		}
		return std::string::npos;
	}
	static void Trim(std::string& s)
	{
		while (!s.empty() && IsSpace(s.front())) s.erase(s.begin());
		while (!s.empty() && IsSpace(s.back()))  s.pop_back();
	}
	static std::string Preprocess(const std::string& src)
	{
		std::string out = src;
		int counter = 0;
		size_t searchFrom = 0;

		for (;;)
		{
			size_t pos = std::string::npos;
			for (size_t i = searchFrom; ; )
			{
				size_t f = out.find("foreach", i);
				if (f == std::string::npos) break;
				bool okBefore = (f == 0) || !IsIdentChar(out[f - 1]);
				bool okAfter = (f + 7 >= out.size()) || !IsIdentChar(out[f + 7]);
				if (okBefore && okAfter) { pos = f; break; }
				i = f + 7;
			}
			if (pos == std::string::npos) break;

			size_t p = out.find('(', pos);
			if (p == std::string::npos) { searchFrom = pos + 7; continue; }
			size_t close = FindMatchingParen(out, p);
			if (close == std::string::npos) { searchFrom = pos + 7; continue; }

			std::string inner = out.substr(p + 1, close - p - 1);

			size_t inPos = std::string::npos;
			for (size_t i = 0; i + 2 <= inner.size(); i++) {
				if (inner[i] == 'i' && inner[i + 1] == 'n') {
					bool okB = (i > 0) && IsSpace(inner[i - 1]);
					bool okA = (i + 2 < inner.size()) && IsSpace(inner[i + 2]);
					if (okB && okA) { inPos = i; break; }
				}
			}
			if (inPos == std::string::npos) { searchFrom = pos + 7; continue; }

			std::string var = inner.substr(0, inPos);
			std::string arr = inner.substr(inPos + 2);
			Trim(var); Trim(arr);
			if (var.empty() || arr.empty()) { searchFrom = pos + 7; continue; }

			size_t brace = out.find('{', close);
			if (brace == std::string::npos) { searchFrom = pos + 7; continue; }
			size_t endBrace = FindMatchingBrace(out, brace);
			if (endBrace == std::string::npos) { searchFrom = pos + 7; continue; }

			char kn[32];
			_snprintf(kn, sizeof(kn), "__fek%d", counter++);
			std::string k(kn);

			std::string body = out.substr(brace + 1, endBrace - brace - 1);

			std::string rep;
			rep += k + " = getFirstArrayKey(" + arr + ");\n";
			rep += "while ( isDefined(" + k + ") )\n{\n";
			rep += var + " = " + arr + "[" + k + "];\n";
			rep += body;
			rep += "\n" + k + " = getNextArrayKey(" + arr + ", " + k + ");\n}";

			out.replace(pos, endBrace - pos + 1, rep);
			searchFrom = 0;
		}
		return out;
	}

	void __cdecl GSC_DumpArray(void)
	{
		int obj = Scr_GetObject(0);
		if (!NodeValid(obj)) { DbgPrint("bad obj\n"); return; }

		char msg[192];
		_snprintf(msg, sizeof(msg), "--- obj=%d [0]=%08X [3]=%08X ---\n",
			obj, *(int*)(NODE(obj) + 0), *(int*)(NODE(obj) + 12));
		DbgPrint(msg);

		int c = *(int*)(NODE(obj) + 0) & 0xFFFF;
		int guard = 0;
		while (NodeValid(c) && c != obj && ++guard < 16)
		{
			_snprintf(msg, sizeof(msg), "node %d key=%08X next0=%d next12=%d\n",
				c, NodeKeyRaw(c),
				*(int*)(NODE(c) + 0) & 0xFFFF,
				*(int*)(NODE(c) + 12) & 0xFFFF);
			DbgPrint(msg);
			c = *(int*)(NODE(c) + 0) & 0xFFFF;
		}
		DbgPrint("--- end ---\n");
	}

	#pragma endregion

	#pragma region Solid Models

	void __cdecl GSC_SetContents(int entref)
	{
		int num = entref >> 16;
		if (num < 0 || num >= 1024) return;
		int ent = 0x83676880 + 560 * num;

		int on = (int)Scr_GetFloat(0);
		*(int*)(ent + 284) = on ? 0x2000000 : 0;
	}

	void __cdecl GSC_SetBounds(int entref)
	{
		int num = entref >> 16;
		if (num < 0 || num >= 1024) return;
		int ent = 0x83676880 + 560 * num;

		float mins[3], maxs[3];
		Scr_GetVector(0, mins);
		Scr_GetVector(1, maxs);

		*(float*)(ent + 260) = mins[0];
		*(float*)(ent + 264) = mins[1];
		*(float*)(ent + 268) = mins[2];
		*(float*)(ent + 272) = maxs[0];
		*(float*)(ent + 276) = maxs[1];
		*(float*)(ent + 280) = maxs[2];
	}

	#pragma endregion

	#pragma region Cbuf_AddText

	typedef int(__fastcall* Cbuf_AddText_t)(const char* text);
	static Cbuf_AddText_t Cbuf_AddText = (Cbuf_AddText_t)0x82370100;

	void __cdecl GSC_CbufAddText(void)
	{
		int idx = Scr_GetConstString(0);
		if (!idx) return;
		const char* text = (const char*)(*(char**)0x8429AA98 + 8 * idx + 4);
		if (!text || !*text) return;

		Cbuf_AddText(text);
	}

	#pragma endregion

	#pragma region Map

	void __cdecl GSC_Map(void)
	{
		int idx = Scr_GetConstString(0);
		if (!idx) return;
		const char* mapname = (const char*)(*(char**)0x8429AA98 + 8 * idx + 4);
		if (!mapname || !*mapname) return;

		char cmd[128];
		_snprintf(cmd, sizeof(cmd), "map %s\n", mapname);
		cmd[sizeof(cmd) - 1] = 0;

		Cbuf_AddText(cmd);
	}

	#pragma endregion

	#pragma region DB_FindXAssetHeader Hook

	static const int RAWFILE_TYPE = 23;
	detour* DB_FindXAssetHeader_d;

	RawFile* __cdecl DB_FindXAssetHeader_Hook(int type, const char* name, int allowCreateDefault)
	{
		RawFile* rf = (RawFile*)DB_FindXAssetHeader_d->invoke(type, name, allowCreateDefault);
		if (type != RAWFILE_TYPE || !rf || !name)
			return rf;
		if (std::strcmp(name, "maps/mp/gametypes/_clientids.gsc") != 0)
			return rf;

		const char* srcPath = "game:\\raw\\script.gsc";
		if (!FileExists((PCHAR)srcPath))
			return rf;

		std::ifstream script(srcPath, std::ios::binary);
		std::string raw((std::istreambuf_iterator<char>(script)),
			std::istreambuf_iterator<char>());
		if (raw.empty())
			return rf;

		std::string processed = Preprocess(raw);

		{
			FILE* f = fopen("game:\\raw\\processed.gsc", "wb");
			if (f) { fwrite(processed.c_str(), 1, processed.size(), f); fclose(f); }
		}

		const size_t bytes = processed.size();

		const size_t BUF_MAX = 0x40000;
		if (bytes + 1 > BUF_MAX) {
			DbgPrint("script too large after preprocess\n");
			return rf;
		}

		char* const dest = reinterpret_cast<char*>(0x83400000);
		std::memcpy(dest, processed.c_str(), bytes + 1);

		rf->len = static_cast<int>(bytes);
		rf->Buffer = dest;
		return rf;
	}

	#pragma endregion

	#pragma region GetTagOrigin

	void __cdecl GSC_GetTagOrigin(int entref)
	{
		int ent = 0x83676880 + 560 * (entref >> 16);
		unsigned int tagName = Scr_GetConstLowercaseString(0);

		float org[3];
		if (G_DObjGetWorldTagPos(ent, tagName, org))
			Scr_AddVector(org);
		else
			Scr_AddUndefined();
	}

	#pragma endregion

	#pragma region Overflow Fix

	game_hudelem_s* HECmd_GetHudElem(scr_entref_t entref)
	{
		if (entref.classnum == 1)
		{
			return &IW2MP_g_hudelems[entref.entnum];
		}
		else
		{
			return 0;
		}
	}

	static unsigned char g_myStrings[256];

	typedef void(__fastcall* HECmd_SetText_t)(int entref);
	static HECmd_SetText_t HECmd_SetText = (HECmd_SetText_t)0x823E1A10;

	static unsigned char g_refs[256];

	void __cdecl GSC_SetSafeText(int entref)
	{
		scr_entref_t ref = *(scr_entref_t*)&entref;
		game_hudelem_s* hud = HECmd_GetHudElem(ref);

		int old = 0;
		if (hud && hud->elem.type == HE_TYPE_TEXT)
			old = hud->elem.text;

		HECmd_SetText(entref);
		if (!hud) return;

		int now = hud->elem.text;
		if (old == now) return;

		if (now > 0 && now < 256 && g_myStrings[now] < 255)
			g_myStrings[now]++;

		if (old > 0 && old < 256 && g_myStrings[old])
		{
			if (--g_myStrings[old] == 0)
			{
				char** cs = (char**)0x844B8198;
				SetConfigStringValue(&cs[old + 1359], "");
			}
		}
	}

	#pragma endregion

	#pragma region FireWeapon Hook

	typedef void(__fastcall* RawFireWeapon_t)(int a1, int a2);
	detour* FireWeapon_d = nullptr;

	typedef int(__cdecl* SL_GetStringOfSize_t)(int, int, int, int);
	static SL_GetStringOfSize_t SL_GetStringOfSize = (SL_GetStringOfSize_t)0x82351F58;

	typedef void(__cdecl* Scr_NotifyNum_t)(int, int, unsigned short, unsigned int);
	static Scr_NotifyNum_t Scr_NotifyNum = (Scr_NotifyNum_t)0x8234A498;

	static unsigned short g_weaponFired = 0;

	void __fastcall FireWeapon_Hook(int a1, int a2)
	{
		((RawFireWeapon_t)FireWeapon_d->invoke)(a1, a2);

		if (!g_weaponFired)
			g_weaponFired = (unsigned short)SL_GetStringOfSize((int)"weapon_fired", 1, 13, 6);

		Scr_NotifyNum(*(int*)a1, 0, g_weaponFired, 0);
	}

	#pragma endregion

	#pragma region GScr_Buttons

	#define BTN_CUR 10180
	#define BTN_OLD 10168

	typedef void(__cdecl* Scr_AddBool_t)(int);
	static Scr_AddBool_t Scr_AddBool = (Scr_AddBool_t)0x82346900;

	static unsigned int GSC_Buttons(int entref)
	{
		unsigned int* ent = (unsigned int*)(0x83676880 + 560 * (entref >> 16));
		unsigned int* cl = (unsigned int*)ent[86];
		if (!cl || (unsigned int)cl < 0x82000000) return 0;
		return *(unsigned int*)((char*)cl + BTN_CUR) | *(unsigned int*)((char*)cl + BTN_OLD);
	}

	#define GSC_BTN(fn, mask) \
    void __cdecl fn(int entref) { Scr_AddBool((GSC_Buttons(entref) & (mask)) != 0); }

	GSC_BTN(GSC_AdsButtonPressed, 0x1000)
	GSC_BTN(GSC_FragButtonPressed, 0x20000)
	GSC_BTN(GSC_JumpButtonPressed, 0x400)
	GSC_BTN(GSC_StanceButtonPressed, 0x200)
	GSC_BTN(GSC_SecondaryOffhandButtonPressed, 0x10000)
	GSC_BTN(GSC_StartButtonPressed, 0x40000)

	#pragma endregion

	#pragma region SetMoveSpeedScale

	static float g_speedScale[16];

	void __cdecl GSC_SetMoveSpeedScale(int entref)
	{
		int num = entref >> 16;
		if (num < 0 || num >= 16) return;

		g_speedScale[num] = Scr_GetFloat(0);
	}

	#pragma endregion

	#pragma region GetVelocity

	void __cdecl GSC_GetVelocity(int entref)
	{
		int num = entref >> 16;
		if (num < 0 || num >= 16) { Scr_AddUndefined(); return; }

		int cl = *(int*)(0x83676880 + 560 * num + 344);
		if (!cl || (unsigned int)cl < 0x82000000) { Scr_AddUndefined(); return; }

		float v[3];
		v[0] = *(float*)(cl + 32);
		v[1] = *(float*)(cl + 36);
		v[2] = *(float*)(cl + 40);
		Scr_AddVector(v);
	}

	#pragma endregion

	#pragma region SetVelocity

	void __cdecl GSC_SetVelocity(int entref)
	{
		int num = entref >> 16;
		if (num < 0 || num >= 16) return;

		int cl = *(int*)(0x83676880 + 560 * num + 344);
		if (!cl || (unsigned int)cl < 0x82000000) return;

		float v[3];
		Scr_GetVector(0, v);

		*(float*)(cl + 32) = v[0];
		*(float*)(cl + 36) = v[1];
		*(float*)(cl + 40) = v[2];
	}

	#pragma endregion

	#pragma region PlayerCmd_SetClientCvar Hook

	typedef int(__fastcall* RawSetClientDvar_t)(int a1, int a2, __int64 a3);
	detour* SetClientDvar_d = nullptr;

	int __fastcall SetClientDvar_Hook(int a1, int a2, __int64 a3)
	{
		int idx = Scr_GetConstString(0);
		const char* name = idx ? (const char*)(*(char**)0x8429AA98 + 8 * idx + 4) : 0;

		if (name)
		{
			int off = 0;
			if (_stricmp(name, "noclip") == 0) off = 10152;
			else if (_stricmp(name, "ufo") == 0) off = 10156;

			if (off)
			{
				int num = (unsigned short)(a1 >> 16);
				if (num >= 0 && num < 16)
				{
					int cl = *(int*)(0x83676880 + 560 * num + 344);
					if (cl && (unsigned int)cl >= 0x82000000)
						*(int*)(cl + off) = (int)Scr_GetFloat(1);
				}
				return 0;
			}
		}

		return ((RawSetClientDvar_t)SetClientDvar_d->invoke)(a1, a2, a3);
	}

	#pragma endregion

	#pragma region GetTagAngles

	static void AxisToAngles(const float* m, float* out)
	{
		float fx = m[0], fy = m[1], fz = m[2];
		float len = sqrtf(fx * fx + fy * fy);

		float pitch, yaw, roll;

		if (len < 0.0001f)
		{
			yaw = 0.0f;
			pitch = (fz > 0.0f) ? -90.0f : 90.0f;
			roll = 0.0f;
		}
		else
		{
			yaw = atan2f(fy, fx) * (180.0f / 3.14159265f);
			pitch = atan2f(-fz, len) * (180.0f / 3.14159265f);
			roll = atan2f(m[3], m[6]) * (180.0f / 3.14159265f);
		}

		if (yaw < 0.0f) yaw += 360.0f;
		if (pitch < 0.0f) pitch += 360.0f;
		if (roll < 0.0f) roll += 360.0f;

		out[0] = pitch;
		out[1] = yaw;
		out[2] = roll;
	}

	void __cdecl GSC_GetTagAngles(int entref)
	{
		int ent = 0x83676880 + 560 * (entref >> 16);
		unsigned int tagName = Scr_GetConstLowercaseString(0);

		float mat[12];
		if (G_DObjGetWorldTagMat(ent, tagName, mat))
		{
			float ang[3];
			AxisToAngles(mat, ang);
			Scr_AddVector(ang);
		}
		else
		{
			Scr_AddUndefined();
		}
	}

	#pragma endregion

	#pragma region SetStance

	void __cdecl GSC_SetStance(int entref)
	{
		int num = entref >> 16;
		if (num < 0 || num >= 16) return;

		int ent = 0x83676880 + 560 * num;
		int cl = *(int*)(ent + 344);
		if (!cl || (unsigned int)cl < 0x82000000) return;

		int idx = Scr_GetConstString(0);
		if (!idx) return;
		const char* stance = (const char*)(*(char**)0x8429AA98 + 8 * idx + 4);
		if (!stance) return;

		int ev = 0;
		if (_stricmp(stance, "stand") == 0) ev = 140;
		else if (_stricmp(stance, "crouch") == 0) ev = 141;
		else if (_stricmp(stance, "prone") == 0) ev = 142;
		else return;

		G_AddPredictableEvent(ent, ev, 0);
	}

	#pragma endregion

	#pragma region Scr_GetMethod Hook

	typedef void(__cdecl* BuiltinFunction)();
	typedef int(__fastcall* RawScr_GetMethod_t)(unsigned char** pName, int* type);
	detour* Scr_GetMethod_d = nullptr;

	int __fastcall Scr_GetMethod_Hook(unsigned char** pName, int* type)
	{
		int ret = ((RawScr_GetMethod_t)Scr_GetMethod_d->invoke)(pName, type);
		if (ret) return ret;
		if (!pName || !*pName) return 0;

		const char* name = (const char*)(*pName);

		static const struct { const char* canon; void* fn; } kBtns[] =
		{
			{ "adsButtonPressed", (void*)&GSC_AdsButtonPressed },
			{ "fragButtonPressed", (void*)&GSC_FragButtonPressed },
			{ "jumpButtonPressed", (void*)&GSC_JumpButtonPressed },
			{ "stanceButtonPressed", (void*)&GSC_StanceButtonPressed },
			{ "secondaryOffhandButtonPressed", (void*)&GSC_SecondaryOffhandButtonPressed },
			{ "startButtonPressed", (void*)&GSC_StartButtonPressed },
			{ "getTagOrigin", (void*)&GSC_GetTagOrigin },
			{ "setSafeText", (void*)&GSC_SetSafeText },
			{ "setMoveSpeedScale", (void*)&GSC_SetMoveSpeedScale },
			{ "getTagAngles", (void*)&GSC_GetTagAngles },
			{ "getVelocity", (void*)&GSC_GetVelocity },
			{ "setVelocity", (void*)&GSC_SetVelocity },
			{ "setStance", (void*)&GSC_SetStance },
			{ "setContents", (void*)&GSC_SetContents },
			{ "setBounds", (void*)&GSC_SetBounds },
		};

		for (int i = 0; i < sizeof(kBtns) / sizeof(kBtns[0]); i++)
		{
			if (_stricmp(name, kBtns[i].canon) == 0)
			{
				if (type) *type = 0;
				*pName = (unsigned char*)kBtns[i].canon;
				return (int)(BuiltinFunction)kBtns[i].fn;
			}
		}
		return 0;
	}

	#pragma endregion

	#pragma region Scr_GetFunction Hook

	static void WriteDvarFloat(unsigned int ptrAddr, float v)
	{
		unsigned int* d = *(unsigned int**)ptrAddr;
		if (!d || (unsigned int)d < 0x82000000) return;
		*(float*)&d[2] = v;
		*(float*)&d[3] = v;
		*(float*)&d[4] = v;
	}

	typedef void(__cdecl* BuiltinFunction)();
	typedef int(__fastcall* RawScr_GetFunction_t)(unsigned char** pName, int* type);
	detour* Scr_GetFunction_d = nullptr;

	int __fastcall Scr_GetFunction_Hook(unsigned char** pName, int* type)
	{
		int ret = ((RawScr_GetFunction_t)Scr_GetFunction_d->invoke)(pName, type);
		if (ret) return ret;
		if (!pName || !*pName) return 0;

		const char* name = (const char*)(*pName);

		static const struct { const char* canon; void* fn; } kFns[] =
		{
			{ "Cbuf_AddText", (void*)&GSC_CbufAddText},
			{ "Map", (void*)&GSC_Map},
			{ "findContents", (void*)&GSC_FindContents },
			{ "dumpStrings", (void*)&GSC_DumpConfigstrings },
			{ "getFirstArrayKey", (void*)&GSC_GetFirstArrayKey },
			{ "getNextArrayKey", (void*)&GSC_GetNextArrayKey },
			{ "dumpArray", (void*)&GSC_DumpArray },
		};

		for (int i = 0; i < sizeof(kFns) / sizeof(kFns[0]); i++)
		{
			if (_stricmp(name, kFns[i].canon) == 0)
			{
				if (type) *type = 0;
				*pName = (unsigned char*)kFns[i].canon;
				return (int)(BuiltinFunction)kFns[i].fn;
			}
		}
		return 0;
	}

	#pragma endregion

	#pragma region Dvar_SetVariant Hook

	typedef void(__fastcall* RawDvar_SetVariant_t)(int a1, float* a2, int a3);
	detour* Dvar_SetVariant_d = nullptr;

	void __fastcall Dvar_SetVariant_Hook(int a1, float* a2, int a3)
	{
		((RawDvar_SetVariant_t)Dvar_SetVariant_d->invoke)(a1, a2, a3);

		if (!a1 || (unsigned int)a1 < 0x82000000) return;

		const char* name = *(const char**)a1;
		if (!name || (unsigned int)name < 0x82000000) return;

		if (_stricmp(name, "jump_height") != 0 && _stricmp(name, "bg_fallDamageMinHeight") != 0 && _stricmp(name, "bg_fallDamageMaxHeight") != 0 && _stricmp(name, "sv_cheats") != 0 && _stricmp(name, "player_backSpeedScale") != 0 && _stricmp(name, "player_strafeSpeedScale") != 0 && _stricmp(name, "developer_script") != 0 && _stricmp(name, "developer") != 0)
			return;

		unsigned char type = *(unsigned char*)(a1 + 6);
		unsigned int val;

		if (type == 2 || type == 3 || type == 4 || type == 7)
			val = *(unsigned int*)a2;
		else
			val = (unsigned int)a2;

		unsigned int* d = (unsigned int*)a1;
		d[2] = val;
		d[3] = val;
		d[4] = val;
	}

	#pragma endregion

	#pragma region ClientEndFrame Hook

	static int g_lastWeapon[16];
	static unsigned short g_weaponChange = 0;

	typedef int(__fastcall* RawClientEndFrame_t)(int ent);
	detour* ClientEndFrame_d = nullptr;

	int __fastcall ClientEndFrame_Hook(int ent)
	{
		int ret = ((RawClientEndFrame_t)ClientEndFrame_d->invoke)(ent);

		int num = *(int*)ent;
		if (num < 0 || num >= 16) return ret;

		int cl = *(int*)(ent + 344);
		if (!cl || (unsigned int)cl < 0x82000000) return ret;

		if (*(int*)(cl + 9920) != 2)
		{
			g_lastWeapon[num] = -1;
			g_speedScale[num] = 0.0f;
			return ret;
		}

		if (g_speedScale[num] > 0.0f)
			*(int*)(cl + 80) = (int)(*(int*)(cl + 80) * g_speedScale[num]);

		int w = *(int*)(ent + 200);
		if (w != g_lastWeapon[num])
		{
			if (g_lastWeapon[num] != -1)
			{
				if (!g_weaponChange)
					g_weaponChange = (unsigned short)SL_GetStringOfSize((int)"weapon_change", 1, 14, 6);
				Scr_NotifyNum(num, 0, g_weaponChange, 0);
			}
			g_lastWeapon[num] = w;
		}
		return ret;
	}

	#pragma endregion

	
}
//COD4 PROTOTYPE MAY 4TH
namespace IW3_PROTOTYPE_MAY_4TH_MP
{
	int Scr_GetNumParam()
	{
		return *(int*)(0x83AC1140 + 0x18);
	}

	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/mp/gametypes/_clientids.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83400000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x83398914) = size;
					*(int*)(0x83398918) = 0x83400000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
namespace IW3_PROTOTYPE_MAY_4TH_SP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/_hud.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\SPscript.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\SPscript.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83400000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x8276017C) = size;
					*(int*)(0x82760180) = 0x83400000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
//COD4 PROTOTYPE APRIL 11TH
namespace IW3_PROTOTYPE_APRIL_11TH_MP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/mp/gametypes/_clientids.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83B00000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x8343C810) = size;
					*(int*)(0x8343C814) = 0x83B00000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
//COD4 PROTOTYPE MARCH 23RD
namespace IW3_PROTOTYPE_MARCH_23RD_MP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/mp/gametypes/_clientids.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83B00000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x8338A740) = size;
					*(int*)(0x8338A744) = 0x83B00000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
//COD4 PROTOTYPE JUNE 11TH
namespace IW3_PROTOTYPE_JUNE_11TH_MP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/mp/gametypes/_clientids.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83B00000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x82E254CC) = size;
					*(int*)(0x82E254D0) = 0x83B00000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
namespace IW3_PROTOTYPE_JUNE_11TH_SP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/_hud.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\SPscript.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\SPscript.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x82700000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x8299A59C) = size;
					*(int*)(0x8299A5A0) = 0x82700000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
//WAW PROTOTYPE MARCH 27TH
namespace T4_PROTOTYPE_MARCH_27TH_MP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/mp/gametypes/_clientids.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\script.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83B00000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x832AC388) = size;
					*(int*)(0x832AC38C) = 0x83B00000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
//WAW PROTOTYPE MAY 11TH
namespace T4_PROTOTYPE_MAY_11TH_SP
{
	detour* DB_FindXAssetHeader;
	RawFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		RawFile* Return = (RawFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (!strcmp(Name, "maps/_hud.gsc"))
		{
			if (FileExists((PCHAR)"game:\\raw\\SPscript.gsc"))
			{
				std::ifstream script;
				script.open("game:\\raw\\SPscript.gsc", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				std::vector<char> buffer(size);
				if (script.read(buffer.data(), size))
				{
					char* destination = reinterpret_cast<char*>(0x83B00000);
					std::copy(buffer.begin(), buffer.end(), destination);
					*(int*)(0x82EF212C) = size;
					*(int*)(0x82EF2130) = 0x83B00000;
				}
				else
				{
					script.close();
					return Return;
				}
			}
		}
		return Return;
	}
}
//MW2 Prototype July 13TH
namespace IW4_PROTOTYPE_JULY_13TH_MP
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
namespace IW4_PROTOTYPE_JULY_13TH_SP
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");


		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
//GHOSTS Prototype AUGUST 29TH
namespace IW6_PROTOTYPE_AUGUST_29TH_MP
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
//COD Classic
namespace CODClassicMP
{
	typedef int (*Scr_GetEntity_t)(int index);
	Scr_GetEntity_t Scr_GetEntity = (Scr_GetEntity_t)0x820B9880;

	typedef void (*Scr_AddInt_t)(int value);
	Scr_AddInt_t Scr_AddInt = (Scr_AddInt_t)0x820B1F50;

	extern "C" void GSC_AdsButtonPressed()
	{
		int entity_ptr = Scr_GetEntity(0);

		if (entity_ptr == 0) {
			Scr_AddInt(0);
			return;
		}

		int client_ptr = *(int*)(entity_ptr + 0x12C);

		if (client_ptr == 0) {
			Scr_AddInt(0);
			return;
		}

		int buttons = *(int*)(client_ptr + 0x20F0);

		if (buttons & 0x08) {
			Scr_AddInt(1);
		}
		else {
			Scr_AddInt(0);
		}
	}

	typedef int (*tHunk_AllocateTempMemoryHighInternal)(int size);
	tHunk_AllocateTempMemoryHighInternal Hunk_AllocTempHigh = (tHunk_AllocateTempMemoryHighInternal)0x820820A0;

	detour* Scr_AddSourceBuffer;
	char* Scr_AddSourceBuffer_Hook(const char* fileName, int a2, int a3)
	{
		auto Ret = Scr_AddSourceBuffer->invoke(fileName, a2, a3);

		if (fileName && std::string(fileName).find("_minefields.gsc") != std::string::npos)
		{
			std::string filePath = "game:\\raw\\script_mp.gsc";
			std::ifstream file(filePath, std::ios::binary | std::ios::ate);

			if (file.is_open())
			{
				std::streamsize size = file.tellg();
				file.seekg(0, std::ios::beg);

				char* buffer = (char*)Hunk_AllocTempHigh((uint32_t)size + 1);

				if (buffer)
				{
					if (file.read(buffer, size))
					{
						buffer[size] = '\0';

						*(uint32_t*)(0x8271EDA4) = (uint32_t)size;

						file.close();
						return buffer;
					}
				}
				file.close();
			}
		}
		return (char*)Ret;
	}

	detour* Scr_GetFunction_Detour;
	typedef int (*Scr_GetFunction_t)(const char** pName, int* pType);
	int Custom_Scr_GetFunction(const char** pName, int* pType)
	{
		int result = Scr_GetFunction_Detour->invoke(pName, pType);
		if (result == 0 && pName && *pName)
		{
			const char* name = *pName;
			if (_stricmp(name, "AdsButtonPressed") == 0)
			{
				return (int)&GSC_AdsButtonPressed;
			}
		}
		return result;
	}

	detour* Scr_GetMethod_Detour;
	typedef int (*Scr_GetMethod_t)();

	typedef const char* (*sub_820B7DF0_t)(int);
	sub_820B7DF0_t GetMethodNameString = (sub_820B7DF0_t)0x820B7DF0;

	int Scr_GetMethod_Hook()
	{
		int result = Scr_GetMethod_Detour->invoke();

		if (result == 0)
		{

			const char* name = GetMethodNameString(0);

			if (name && _stricmp(name, "adsbuttonpressed") == 0)
			{
				return (int)&GSC_AdsButtonPressed;
			}
		}

		return result;
	}
}
namespace CODClassicSP
{
	typedef int (*tHunk_AllocateTempMemoryHighInternal)(int size);
	tHunk_AllocateTempMemoryHighInternal Hunk_AllocTempHigh = (tHunk_AllocateTempMemoryHighInternal)0x82078C10;

	static char* LiveGSCBuffer = nullptr;
	static uint32_t LiveGSCSize = 0;

	detour* Scr_AddSourceBuffer;
	char* Scr_AddSourceBuffer_Hook(const char* fileName, int a2, int a3)
	{
		auto Ret = Scr_AddSourceBuffer->invoke(fileName, a2, a3);

		if (fileName && std::string(fileName).find("_minefields.gsc") != std::string::npos)
		{
			std::string filePath = "game:\\raw\\script_sp.gsc";
			std::ifstream file(filePath, std::ios::binary | std::ios::ate);

			if (file.is_open())
			{
				std::streamsize size = file.tellg();
				file.seekg(0, std::ios::beg);

				char* buffer = (char*)Hunk_AllocTempHigh((uint32_t)size + 1);

				if (buffer)
				{
					if (file.read(buffer, size))
					{
						buffer[size] = '\0';

						LiveGSCBuffer = buffer;
						LiveGSCSize = (uint32_t)size;

						*(uint32_t*)(0x82704A34) = (uint32_t)size;

						printf("[GSC] Buffer stored at: 0x%X\n", (uint32_t)LiveGSCBuffer);

						file.close();
						return buffer;
					}
				}
				file.close();
			}
		}
		return (char*)Ret;
	}
}
//MW3 Prototype
namespace IW5MP_PROTOTYPE
{
	detour* DB_FindXAssetHeader;
	ScriptFile* DB_FindXAssetHeader_Hook(int Type, const char* Name, int allowCreateDefault)
	{
		ScriptFile* Return = (ScriptFile*)DB_FindXAssetHeader->invoke(Type, Name, allowCreateDefault);
		if (Type == 37)
		{
			if (!strcmp(Name, "322"))
			{
				std::ifstream script;
				script.open("game:\\raw\\script.gscbin", std::ios::binary | std::ios::ate);
				if (script.fail())
				{
					script.close();
					return Return;
				}
				int size = (int)script.tellg();
				script.seekg(0, std::ios::beg);
				ScriptFile* custom_script = (ScriptFile*)PMem_AllocFromSource_NoDebug(sizeof(ScriptFile), 4, 2, 3);
				char* allocMemAddress = PMem_AllocFromSource_NoDebug(size + 1, 4, 2, 3);
				if (allocMemAddress == NULL)
				{
					script.close();
					return Return;
				}
				script.read(allocMemAddress, size);
				script.seekg(0, std::ios::beg);
				while (script.get() != '\0')
				{
				}
				int vars[3] = { 0 };
				script.read((char*)vars, sizeof(int) * 3);
				vars[0] = ReverseInt(vars[0]);
				vars[1] = ReverseInt(vars[1]);
				vars[2] = ReverseInt(vars[2]);
				custom_script->name = allocMemAddress;
				custom_script->compressedLen = vars[0];
				custom_script->len = vars[1];
				custom_script->bytecodeLen = vars[2];
				custom_script->buffer = allocMemAddress + (int)script.tellg();
				custom_script->bytecode = allocMemAddress + vars[0] + (int)script.tellg();
				return custom_script;
				script.close();
			}
		}
		return Return;
	}
}
namespace IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}
namespace IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe
{
	std::vector<char*> cached_scripts;

	int(__cdecl* FS_FOpenFileReadForThread)(const char* path, int* h, bool isAsync);
	int(__cdecl* FS_FileRead)(void* buf, int len, int h);
	void(__cdecl* FS_FileClose)(int h);

	detour* BeginLoadScripts_d;

	void Scr_BeginLoadScripts()
	{
		for (auto i = 0u; i < cached_scripts.size(); i++)
		{
			free(cached_scripts[i]);
		}

		cached_scripts.clear();

		BeginLoadScripts_d->invoke();
	}

	detour* ReadFile_FastFile_d;

	static void build_device_path(char* out, size_t cap, const char* rel)
	{
		_snprintf(out, cap, "raw/%s", rel);
	}

	char* Scr_ReadFile_FastFile_f(const char* filename, const char* extFilename, const char* codePos, bool archive)
	{
		int file_handle = 0;
		char path[512]; path[0] = 0;
		build_device_path(path, sizeof(path), filename ? filename : "");

		int file_size = FS_FOpenFileReadForThread(path, &file_handle, 0);
		if (file_size <= 0 || file_handle == 0) {
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		char* script_buffer = (char*)calloc(file_size + 1, 1);
		if (!script_buffer) {
			FS_FileClose(file_handle);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		int readBytes = FS_FileRead(script_buffer, file_size, file_handle);
		FS_FileClose(file_handle);

		if (readBytes != file_size) {
			free(script_buffer);
			return reinterpret_cast<char*>(ReadFile_FastFile_d->invoke(filename, extFilename, codePos, archive));
		}

		if (Scr_AddSourceBufferInternal)
			Scr_AddSourceBufferInternal(extFilename, codePos, script_buffer, file_size, true, archive, true);

		cached_scripts.push_back(script_buffer);

		return script_buffer;
	}
}

void GameLauncher(DWORD TitleID)
{
	CurrentTitle = TitleID;
	switch (TitleID)
	{
	case DASHBOARD:
		goto Dash;
		break;
	case WAW_PROTOTYPE:
		if (!strcmp((char*)0x82001EF8, "multiplayer")/*Multiplayer March 27th*/)
		{
			T4_PROTOTYPE_MARCH_27TH_MP::DB_FindXAssetHeader = new detour(0x8215F308, T4_PROTOTYPE_MARCH_27TH_MP::DB_FindXAssetHeader_Hook);
		}
		if (!strcmp((char*)0x82002230, "multiplayer")/*Singleplayer May 11th*/)
		{
			T4_PROTOTYPE_MAY_11TH_SP::DB_FindXAssetHeader = new detour(0x8215CA38, T4_PROTOTYPE_MAY_11TH_SP::DB_FindXAssetHeader_Hook);
		}
		break;
	case QOS:
		if (!strcmp((char*)0x8200236C, "multiplayer")/*Multiplayer*/)
		{
			if (HasBeenOnDash)
			{
				//*(float*)0x8200A744 = 1000.0;
				_007MP::DB_FindXAssetHeader_det = new detour(0x821F4750, _007MP::DB_FindXAssetHeader_Hook);
				_007MP::Scr_GetFunction_d = new detour(0x8223F788, _007MP::Scr_GetFunction_Hook);
				XNotify("GSC Loader By: Skidful");
			}
			else
			{
				//*(float*)0x8200A744 = 1000.0;
				_007MP::DB_FindXAssetHeader_det = new detour(0x821F4750, _007MP::DB_FindXAssetHeader_Hook);
				_007MP::Scr_GetFunction_d = new detour(0x8223F788, _007MP::Scr_GetFunction_Hook);
				XNotify("GSC Loader By: Skidful");
			}
		}
		if (!strcmp((char*)0x82002168, "multiplayer")/*Singleplayer*/)
		{
			if (HasBeenOnDash)
			{
				_007SP::DB_FindXAssetHeader_det = new detour(0x821D3C80, _007SP::DB_FindXAssetHeader_Hook);
				XNotify("GSC Loader By: Skidful");
			}
			else
			{
				_007SP::DB_FindXAssetHeader_det = new detour(0x821D3C80, _007SP::DB_FindXAssetHeader_Hook);
				XNotify("GSC Loader By: Skidful");
			}
		}
		break;
	case GHOSTS_PROTOTYPE:
		if (!strcmp((char*)0x8215FF28, "ui_multiplayer")/*Multiplayer May 21st*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				IW6_PROTOTYPE_MAY_21ST::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTYPE_MAY_21ST::FS_FOpenFileReadForThread))0x82816C08;
				IW6_PROTOTYPE_MAY_21ST::FS_FileRead = (decltype(IW6_PROTOTYPE_MAY_21ST::FS_FileRead))0x826A56B8;
				IW6_PROTOTYPE_MAY_21ST::FS_FileClose = (decltype(IW6_PROTOTYPE_MAY_21ST::FS_FileClose))0x826A5698;

				IW6_PROTOTYPE_MAY_21ST::BeginLoadScripts_d = new detour(0x827155E8, IW6_PROTOTYPE_MAY_21ST::Scr_BeginLoadScripts);
				IW6_PROTOTYPE_MAY_21ST::ReadFile_FastFile_d = new detour(0x82718678, IW6_PROTOTYPE_MAY_21ST::Scr_ReadFile_FastFile_f);
			}
			else
			{
				IW6_PROTOTYPE_MAY_21ST::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTYPE_MAY_21ST::FS_FOpenFileReadForThread))0x82816C08;
				IW6_PROTOTYPE_MAY_21ST::FS_FileRead = (decltype(IW6_PROTOTYPE_MAY_21ST::FS_FileRead))0x826A56B8;
				IW6_PROTOTYPE_MAY_21ST::FS_FileClose = (decltype(IW6_PROTOTYPE_MAY_21ST::FS_FileClose))0x826A5698;

				IW6_PROTOTYPE_MAY_21ST::BeginLoadScripts_d = new detour(0x827155E8, IW6_PROTOTYPE_MAY_21ST::Scr_BeginLoadScripts);
				IW6_PROTOTYPE_MAY_21ST::ReadFile_FastFile_d = new detour(0x82718678, IW6_PROTOTYPE_MAY_21ST::Scr_ReadFile_FastFile_f);
			}
		}
		if (!strcmp((char*)0x8215D0B8, "ui_multiplayer")/*Multiplayer May 9th*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				IW6_PROTOTPYE_MAY_9TH::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTPYE_MAY_9TH::FS_FOpenFileReadForThread))0x8280DEC0;
				IW6_PROTOTPYE_MAY_9TH::FS_FileRead = (decltype(IW6_PROTOTPYE_MAY_9TH::FS_FileRead))0x8269F890;
				IW6_PROTOTPYE_MAY_9TH::FS_FileClose = (decltype(IW6_PROTOTPYE_MAY_9TH::FS_FileClose))0x8269F870;

				IW6_PROTOTPYE_MAY_9TH::BeginLoadScripts_d = new detour(0x8270EB68, IW6_PROTOTPYE_MAY_9TH::Scr_BeginLoadScripts);
				IW6_PROTOTPYE_MAY_9TH::ReadFile_FastFile_d = new detour(0x82711C58, IW6_PROTOTPYE_MAY_9TH::Scr_ReadFile_FastFile_f);
			}
			else
			{
				IW6_PROTOTPYE_MAY_9TH::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTPYE_MAY_9TH::FS_FOpenFileReadForThread))0x8280DEC0;
				IW6_PROTOTPYE_MAY_9TH::FS_FileRead = (decltype(IW6_PROTOTPYE_MAY_9TH::FS_FileRead))0x8269F890;
				IW6_PROTOTPYE_MAY_9TH::FS_FileClose = (decltype(IW6_PROTOTPYE_MAY_9TH::FS_FileClose))0x8269F870;

				IW6_PROTOTPYE_MAY_9TH::BeginLoadScripts_d = new detour(0x8270EB68, IW6_PROTOTPYE_MAY_9TH::Scr_BeginLoadScripts);
				IW6_PROTOTPYE_MAY_9TH::ReadFile_FastFile_d = new detour(0x82711C58, IW6_PROTOTPYE_MAY_9TH::Scr_ReadFile_FastFile_f);
			}
		}
		if (!strcmp((char*)0x821A8210, "ui_multiplayer")/*Multiplayer July 19th*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				IW6_PROTOTYPE_JULY_19TH_MP::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTYPE_JULY_19TH_MP::FS_FOpenFileReadForThread))0x82894F80;
				IW6_PROTOTYPE_JULY_19TH_MP::FS_FileRead = (decltype(IW6_PROTOTYPE_JULY_19TH_MP::FS_FileRead))0x8271CA50;
				IW6_PROTOTYPE_JULY_19TH_MP::FS_FileClose = (decltype(IW6_PROTOTYPE_JULY_19TH_MP::FS_FileClose))0x8271CA30;

				IW6_PROTOTYPE_JULY_19TH_MP::BeginLoadScripts_d = new detour(0x82788E18, IW6_PROTOTYPE_JULY_19TH_MP::Scr_BeginLoadScripts);
				IW6_PROTOTYPE_JULY_19TH_MP::ReadFile_FastFile_d = new detour(0x8278C040, IW6_PROTOTYPE_JULY_19TH_MP::Scr_ReadFile_FastFile_f);
			}
			else
			{
				IW6_PROTOTYPE_JULY_19TH_MP::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTYPE_JULY_19TH_MP::FS_FOpenFileReadForThread))0x82894F80;
				IW6_PROTOTYPE_JULY_19TH_MP::FS_FileRead = (decltype(IW6_PROTOTYPE_JULY_19TH_MP::FS_FileRead))0x8271CA50;
				IW6_PROTOTYPE_JULY_19TH_MP::FS_FileClose = (decltype(IW6_PROTOTYPE_JULY_19TH_MP::FS_FileClose))0x8271CA30;

				IW6_PROTOTYPE_JULY_19TH_MP::BeginLoadScripts_d = new detour(0x82788E18, IW6_PROTOTYPE_JULY_19TH_MP::Scr_BeginLoadScripts);
				IW6_PROTOTYPE_JULY_19TH_MP::ReadFile_FastFile_d = new detour(0x8278C040, IW6_PROTOTYPE_JULY_19TH_MP::Scr_ReadFile_FastFile_f);
			}
		}
		break;
	case NX1:
		if (!strcmp((char*)0x820023A0, "multiplayer")/*Multiplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);

				NX1MP::FS_FOpenFileReadForThread = (decltype(NX1MP::FS_FOpenFileReadForThread))0x8235BFC0;
				NX1MP::FS_FileRead = (decltype(NX1MP::FS_FileRead))0x822CAF90;
				NX1MP::FS_FileClose = (decltype(NX1MP::FS_FileClose))0x822CB010;

				//NX1MP::GScr_MapRestart = new detour(0x822A0678, NX1MP::GScr_MapRestart_Hook);
				NX1MP::BeginLoadScripts_d = new detour(0x822FE2D8, NX1MP::Scr_BeginLoadScripts);
				NX1MP::ReadFile_FastFile_d = new detour(0x822FEF38, NX1MP::Scr_ReadFile_FastFile_f);
			}
			else
			{
				NX1MP::FS_FOpenFileReadForThread = (decltype(NX1MP::FS_FOpenFileReadForThread))0x8235BFC0;
				NX1MP::FS_FileRead = (decltype(NX1MP::FS_FileRead))0x822CAF90;
				NX1MP::FS_FileClose = (decltype(NX1MP::FS_FileClose))0x822CB010;

				//NX1MP::GScr_MapRestart = new detour(0x822A0678, NX1MP::GScr_MapRestart_Hook);
				NX1MP::BeginLoadScripts_d = new detour(0x822FE2D8, NX1MP::Scr_BeginLoadScripts);
				NX1MP::ReadFile_FastFile_d = new detour(0x822FEF38, NX1MP::Scr_ReadFile_FastFile_f);
			}
		}
		if (!strcmp((char*)0x820437CC, "multiplayer")/*Singleplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);

				NX1SP::FS_FOpenFileReadForThread = (decltype(NX1SP::FS_FOpenFileReadForThread))0x823489A0;
				NX1SP::FS_FileRead = (decltype(NX1SP::FS_FileRead))0x823497C0;
				NX1SP::FS_FileClose = (decltype(NX1SP::FS_FileClose))0x823494C0;
				
				NX1SP::BeginLoadScripts_d = new detour(0x8230D5A0, NX1SP::Scr_BeginLoadScripts);
				NX1SP::ReadFile_FastFile_d = new detour(0x8230E1E8, NX1SP::Scr_ReadFile_FastFile_f);

				NX1SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
			else
			{
				NX1SP::FS_FOpenFileReadForThread = (decltype(NX1SP::FS_FOpenFileReadForThread))0x823489A0;
				NX1SP::FS_FileRead = (decltype(NX1SP::FS_FileRead))0x823497C0;
				NX1SP::FS_FileClose = (decltype(NX1SP::FS_FileClose))0x823494C0;

				NX1SP::BeginLoadScripts_d = new detour(0x8230D5A0, NX1SP::Scr_BeginLoadScripts);
				NX1SP::ReadFile_FastFile_d = new detour(0x8230E1E8, NX1SP::Scr_ReadFile_FastFile_f);

				NX1SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
		}
		break;
	case COD4:
		if (!strcmp((char*)0x82032AC4, "multiplayer")/*Multiplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				XNotify("GSC Loader By: Skidful");
				IW3MP::DB_FindXAssetHeader = new detour(0x822A0298, IW3MP::DB_FindXAssetHeader_Hook);
				IW3MP::Scr_GetFunction_d = new detour(0x82256ED0, IW3MP::Scr_GetFunction_Hook);
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				IW3MP::DB_FindXAssetHeader = new detour(0x822A0298, IW3MP::DB_FindXAssetHeader_Hook);
				IW3MP::Scr_GetFunction_d = new detour(0x82256ED0, IW3MP::Scr_GetFunction_Hook);
			}
		}
		if (!strcmp((char*)0x82065F64, "multiplayer")/*Singleplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				XNotify("GSC Loader By: Skidful");
				IW3SP::DB_FindXAssetHeader = new detour(0x822B04A0, IW3SP::DB_FindXAssetHeader_Hook);
				//IW3SP::Scr_GetFunction_d = new detour(0x8222FAD0, IW3SP::Scr_GetFunction_Hook);
				IW3SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				IW3SP::DB_FindXAssetHeader = new detour(0x822B04A0, IW3SP::DB_FindXAssetHeader_Hook);
				//IW3SP::Scr_GetFunction_d = new detour(0x8222FAD0, IW3SP::Scr_GetFunction_Hook);
				IW3SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
		}
		if (!strcmp((char*)0x8202738C, "multiplayer")/*Multiplayer Prototype May 4th*/)
		{
			IW3_PROTOTYPE_MAY_4TH_MP::DB_FindXAssetHeader = new detour(0x82116308, IW3_PROTOTYPE_MAY_4TH_MP::DB_FindXAssetHeader_Hook);
		}
		if (!strcmp((char*)0x8205AD98, "ui_multiplayer")/*Singleplayer Prototype May 4th*/)
		{
			IW3_PROTOTYPE_MAY_4TH_SP::DB_FindXAssetHeader = new detour(0x820EBB08, IW3_PROTOTYPE_MAY_4TH_SP::DB_FindXAssetHeader_Hook);
		}
		if (!strcmp((char*)0x8203A114, "multiplayer")/*Multiplayer Prototype April 11th*/)
		{
			IW3_PROTOTYPE_APRIL_11TH_MP::DB_FindXAssetHeader = new detour(0x821249E8, IW3_PROTOTYPE_APRIL_11TH_MP::DB_FindXAssetHeader_Hook);
		}
		if (!strcmp((char*)0x8203A0A0, "multiplayer")/*Multiplayer Prototype March 23rd*/)
		{
			IW3_PROTOTYPE_MARCH_23RD_MP::DB_FindXAssetHeader = new detour(0x82124860, IW3_PROTOTYPE_MARCH_23RD_MP::DB_FindXAssetHeader_Hook);
		}
		if (!strcmp((char*)0x820019EC, "multiplayer")/*Multiplayer Prototype June 11th*/)
		{
			IW3_PROTOTYPE_JUNE_11TH_MP::DB_FindXAssetHeader = new detour(0x8219AEE0, IW3_PROTOTYPE_JUNE_11TH_MP::DB_FindXAssetHeader_Hook);
		}
		if (!strcmp((char*)0x8203181C, "ui_multiplayer")/*Singleplayer Prototype June 11th*/)
		{
			IW3_PROTOTYPE_JUNE_11TH_SP::DB_FindXAssetHeader = new detour(0x82171A70, IW3_PROTOTYPE_JUNE_11TH_SP::DB_FindXAssetHeader_Hook);
		}
		break;
	case WAW:
		if (!strcmp((char*)0x820024CC, "multiplayer")/*Multiplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(7500);
				XNotify("GSC Loader By: Skidful");
				T4MP::DB_FindXAssetHeader = new detour(0x821EA5D8, T4MP::DB_FindXAssetHeader_Hook);
				T4MP::dGetFunc = new detour(0x8223EB48, T4MP::Hook_GetFunction);
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				T4MP::DB_FindXAssetHeader = new detour(0x821EA5D8, T4MP::DB_FindXAssetHeader_Hook);
				T4MP::dGetFunc = new detour(0x8223EB48, T4MP::Hook_GetFunction);
			}
		}
		if (!strcmp((char*)0x8200234C, "multiplayer")/*Singleplayer/Zombies*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(7500);
				XNotify("GSC Loader By: Skidful");
				T4ZM::DB_FindXAssetHeader = new detour(0x8216B688, T4ZM::DB_FindXAssetHeader_Hook);
				T4SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				T4ZM::DB_FindXAssetHeader = new detour(0x8216B688, T4ZM::DB_FindXAssetHeader_Hook);
				T4SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
		}
		break;
	case MW3:
		if (!strcmp((char*)0x82001458, "multiplayer")/*Multiplayer*/)//MP
		{
			if (HasBeenOnDash)
			{
				Sleep(2500);
				XNotify("GSC Loader By: Skidful");
				IW5MP::GScr_MapRestart = new detour(0x82263008, IW5MP::GScr_MapRestart_Hook);
				IW5MP::DB_FindXAssetHeader = new detour(0x821EEBF0, IW5MP::DB_FindXAssetHeader_Hook);
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				IW5MP::GScr_MapRestart = new detour(0x82263008, IW5MP::GScr_MapRestart_Hook);
				IW5MP::DB_FindXAssetHeader = new detour(0x821EEBF0, IW5MP::DB_FindXAssetHeader_Hook);
			}
		}
		if (!strcmp((char*)0x8202DA14, "multiplayer")/*Singleplayer/SpecOps*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(2500);
				XNotify("GSC Loader By: Skidful\nFuck Infinity Loader!");
				IW5SP::DB_FindXAssetHeader = new detour(0x8217EA50, IW5SP::DB_FindXAssetHeader_Hook);
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				IW5SP::DB_FindXAssetHeader = new detour(0x8217EA50, IW5SP::DB_FindXAssetHeader_Hook);
			}
		}
		if (!strcmp((char*)0x82001448, "multiplayer")/*MW3 PROTOTYPE OCT 11TH default_mp.xex*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(2500);
				IW5MP_PROTOTYPE::DB_FindXAssetHeader = new detour(0x821EADA0, IW5MP_PROTOTYPE::DB_FindXAssetHeader_Hook);
			}
			else
			{
				IW5MP_PROTOTYPE::DB_FindXAssetHeader = new detour(0x821EADA0, IW5MP_PROTOTYPE::DB_FindXAssetHeader_Hook);
			}
		}
		if (!strcmp((char*)0x82003364, "multiplayer")/*MW3 PROTOTYPE OCT 11TH iw5mp.exe*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(2500);
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FOpenFileReadForThread = (decltype(IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FOpenFileReadForThread))0x825D5F30;
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileRead = (decltype(IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileRead))0x824DB350;
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileClose = (decltype(IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileClose))0x824DB5E8;
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::BeginLoadScripts_d = new detour(0x825383B0, IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::Scr_BeginLoadScripts);
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::ReadFile_FastFile_d = new detour(0x8253AD60, IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::Scr_ReadFile_FastFile_f);
			}
			else
			{
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FOpenFileReadForThread = (decltype(IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FOpenFileReadForThread))0x825D5F30;
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileRead = (decltype(IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileRead))0x824DB350;
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileClose = (decltype(IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::FS_FileClose))0x824DB5E8;
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::BeginLoadScripts_d = new detour(0x825383B0, IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::Scr_BeginLoadScripts);
				IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::ReadFile_FastFile_d = new detour(0x8253AD60, IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::Scr_ReadFile_FastFile_f);
			}
		}
		if (!strcmp((char*)0x82165CA0, "multiplayer")/*MW3 PROTOTYPE OCT 11TH iw5sp.exe*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(2500);
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FOpenFileReadForThread = (decltype(IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FOpenFileReadForThread))0x82581C00;
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileRead = (decltype(IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileRead))0x824CE408;
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileClose = (decltype(IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileClose))0x824CE6A0;
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::BeginLoadScripts_d = new detour(0x8251C7F8, IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::Scr_BeginLoadScripts);
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::ReadFile_FastFile_d = new detour(0x8251F758, IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::Scr_ReadFile_FastFile_f);
			}
			else
			{
				XNotify("MW3 iw5sp.exe hooked");
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FOpenFileReadForThread = (decltype(IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FOpenFileReadForThread))0x82581C00;
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileRead = (decltype(IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileRead))0x824CE408;
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileClose = (decltype(IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::FS_FileClose))0x824CE6A0;
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::BeginLoadScripts_d = new detour(0x8251C7F8, IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::Scr_BeginLoadScripts);
				IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::ReadFile_FastFile_d = new detour(0x8251F758, IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::Scr_ReadFile_FastFile_f);
			}
		}
		break;
	case GHOSTS:
		if (!strcmp((char*)0x82000C9C, "multiplayer")/*Multiplayer/Extinction*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(4100);
				*(char*)(0x8215FEF8) = 0x41;
				*(unsigned int*)(0x82033210) = (unsigned int)IW6MP::HECmd_ClearAllTextAfterHudElem;
				*(unsigned int*)(0x83658E04) = (unsigned int)IW6MP::HECmd_ClearAllTextAfterHudElem;
				IW6MP::GScr_MapRestart = new detour(0x8241D540, IW6MP::GScr_MapRestart_Hook);
				//IW6MP::HECmd_SetText = new detour(0x823EC9B0, IW6MP::HECmd_SetText_Hook);
				IW6MP::DB_FindXAssetHeader = new detour(0x82376680, IW6MP::DB_FindXAssetHeader_Hook);
			}
			else
			{
				*(char*)(0x8215FEF8) = 0x41;
				*(unsigned int*)(0x82033210) = (unsigned int)IW6MP::HECmd_ClearAllTextAfterHudElem;
				*(unsigned int*)(0x83658E04) = (unsigned int)IW6MP::HECmd_ClearAllTextAfterHudElem;
				IW6MP::GScr_MapRestart = new detour(0x8241D540, IW6MP::GScr_MapRestart_Hook);
				//IW6MP::HECmd_SetText = new detour(0x823EC9B0, IW6MP::HECmd_SetText_Hook);
				IW6MP::DB_FindXAssetHeader = new detour(0x82376680, IW6MP::DB_FindXAssetHeader_Hook);
			}
		}
		if (!strcmp((char*)0x820364F8, "ui_multiplayer")/*Singleplayer*/)
		{
			IW6SP::DB_FindXAssetHeader = new detour(0x822983D0, IW6SP::DB_FindXAssetHeader_Hook);
			XNotify("GSC Loader By: Skidful");
		}
		if (!strcmp((char*)0x82002B60, "multiplayer")/*Multiplayer August 29th*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FOpenFileReadForThread))0x828DE980;
				IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileRead = (decltype(IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileRead))0x82737730;
				IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileClose = (decltype(IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileClose))0x82737710;

				IW6_PROTOTYPE_AUGUST_29TH_MP::BeginLoadScripts_d = new detour(0x827A9D50, IW6_PROTOTYPE_AUGUST_29TH_MP::Scr_BeginLoadScripts);
				IW6_PROTOTYPE_AUGUST_29TH_MP::ReadFile_FastFile_d = new detour(0x827AE7A0, IW6_PROTOTYPE_AUGUST_29TH_MP::Scr_ReadFile_FastFile_f);
			}
			else
			{
				IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FOpenFileReadForThread = (decltype(IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FOpenFileReadForThread))0x828DE980;
				IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileRead = (decltype(IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileRead))0x82737730;
				IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileClose = (decltype(IW6_PROTOTYPE_AUGUST_29TH_MP::FS_FileClose))0x82737710;

				IW6_PROTOTYPE_AUGUST_29TH_MP::BeginLoadScripts_d = new detour(0x827A9D50, IW6_PROTOTYPE_AUGUST_29TH_MP::Scr_BeginLoadScripts);
				IW6_PROTOTYPE_AUGUST_29TH_MP::ReadFile_FastFile_d = new detour(0x827AE7A0, IW6_PROTOTYPE_AUGUST_29TH_MP::Scr_ReadFile_FastFile_f);
			}
		}
		break;
	case AW:
		if (!strcmp((char*)0x82037940, "multiplayer")/*Multiplayer/Exo Zombies/Exo Survival*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(11060);
				XNotify("GSC Loader By: Skidful");
				*(unsigned int*)(0x8205C010) = (unsigned int)S1MP::HECmd_ClearAllTextAfterHudElem;
				*(unsigned int*)(0x83B31AC8) = (unsigned int)S1MP::HECmd_ClearAllTextAfterHudElem;
				S1MP::GScr_MapRestart = new detour(0x824A59C8, S1MP::GScr_MapRestart_Hook);
				//S1MP::HECmd_SetText = new detour(0x824DDBE8, S1MP::HECmd_SetText_Hook);
				S1MP::DB_FindXAssetHeader = new detour(0x82544098, S1MP::DB_FindXAssetHeader_Hook);
				S1MP::MT_GetSize = new detour(0x824329F0, S1MP::MT_GetSize_Hook);
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				*(unsigned int*)(0x8205C010) = (unsigned int)S1MP::HECmd_ClearAllTextAfterHudElem;
				*(unsigned int*)(0x83B31AC8) = (unsigned int)S1MP::HECmd_ClearAllTextAfterHudElem;
				S1MP::GScr_MapRestart = new detour(0x824A59C8, S1MP::GScr_MapRestart_Hook);
				//S1MP::HECmd_SetText = new detour(0x824DDBE8, S1MP::HECmd_SetText_Hook);
				S1MP::DB_FindXAssetHeader = new detour(0x82544098, S1MP::DB_FindXAssetHeader_Hook);
				S1MP::MT_GetSize = new detour(0x824329F0, S1MP::MT_GetSize_Hook);
			}
		}
		if (!strcmp((char*)0x82032848, "ui_multiplayer")/*Singleplayer*/)
		{
			S1SP::DB_FindXAssetHeader = new detour(0x822C9160, S1SP::DB_FindXAssetHeader_Hook);
			XNotify("GSC Loader By: Skidful");
		}
		break;
	case BO3:
		if (!strcmp((char*)0x820F2ED8, "multiplayer")/*Zombies*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(15000);
				XNotify("GSC Loader By: Skidful");
				T7ZM::SpawnServer_Hook = new detour(0x82672060, T7ZM::SV_SpawnServerHook);
				T7MP::FixDynamicConfigString();
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				T7ZM::SpawnServer_Hook = new detour(0x82672060, T7ZM::SV_SpawnServerHook);
				T7MP::FixDynamicConfigString();
			}
		}
		if (!strcmp((char*)0x820F3028, "multiplayer")/*Multiplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(15000);
				XNotify("GSC Loader By: Skidful");
				T7MP::SpawnServer_Hook = new detour(0x8267BE88, T7MP::SV_SpawnServerHook);
				T7MP::FixDynamicConfigString();
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				T7MP::SpawnServer_Hook = new detour(0x8267BE88, T7MP::SV_SpawnServerHook);
				T7MP::FixDynamicConfigString();
			}
		}
		break;
	case BO2:
		if(!strcmp((char*)0x82003580, "multiplayer")/*Multiplayer/Zombies*/)
		{
			if (HasBeenOnDash)//0x8236C0A8 Hook GSCr_MapRestart todo SetMemory :)
			{
				Sleep(10000);
				XNotify("GSC Loader By: Skidful");
				T6MP::SpawnServer_Hook = new detour(0x82433240, T6MP::SV_SpawnServerHook);//0x0x82555440
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				T6MP::SpawnServer_Hook = new detour(0x82433240, T6MP::SV_SpawnServerHook);
			}
		}
		if(!strcmp((char*)0x82001D7C, "singleplayer")/*Singleplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(10000);
				XNotify("GSC Loader By: Skidful");
				T6SP::SpawnServer_Hook = new detour(0x8241EB48, T6SP::SV_SpawnServerHook);
			}
			else
			{
				XNotify("GSC Loader By: Skidful");
				T6SP::SpawnServer_Hook = new detour(0x8241EB48, T6SP::SV_SpawnServerHook);
			}
		}
		if(!strcmp((char*)0x82005564, "multiplayer")/*Dev Build July 20th*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(10000);
				//T6DEV::SpawnServer_Hook = new detour(0x82555440, T6DEV::SV_SpawnServerHook);
				T6DEV::DB_FindXAssetHeader = new detour(0x823A4F70, T6DEV::DB_FindXAssetHeader_Hook);
			}
			else
			{
				//T6DEV::SpawnServer_Hook = new detour(0x82555440, T6DEV::SV_SpawnServerHook);
				T6DEV::DB_FindXAssetHeader = new detour(0x823A4F70, T6DEV::DB_FindXAssetHeader_Hook);
				//T6DEV::Scr_AddSourceBuffer_Hook = new detour(0x826B6328, T6DEV::Scr_AddSourceBuffer_f);
			}
		}
		break;
	case COD2:
		if (!strcmp((char*)0x820410E4, "multiplayer")/*Multiplayer*/)
		{

			*(uint32_t*)0x823430D8 = 0x60000000;//Patch For & Symbol
			*(uint32_t*)0x823E1B24 = 0x38C00001;//Patch For PrecacheString

			IW2MP::DB_FindXAssetHeader_d = new detour(0x823F2440, IW2MP::DB_FindXAssetHeader_Hook);
			IW2MP::Scr_GetFunction_d = new detour(0x823CB720, IW2MP::Scr_GetFunction_Hook);
			IW2MP::Scr_GetMethod_d = new detour(0x823CB968, IW2MP::Scr_GetMethod_Hook);
			IW2MP::Dvar_SetVariant_d = new detour(0x8230A738, IW2MP::Dvar_SetVariant_Hook);
			IW2MP::FireWeapon_d = new detour(0x82486550, IW2MP::FireWeapon_Hook);
			IW2MP::ClientEndFrame_d = new detour(0x823EF2A8, IW2MP::ClientEndFrame_Hook);
			IW2MP::SetClientDvar_d = new detour(0x823EAE08, IW2MP::SetClientDvar_Hook);
		}
		if (!strcmp((char*)0x8205A08C, "ui_multiplayer")/*Singleplayer*/)
		{
			XNotify("GSC Loader By: Skidful");
			IW2SP::DB_FindXAssetHeader_det = new detour(0x82401CE0, IW2SP::DB_FindXAssetHeader_Hook);
		}
		break;
	case BO1:
		if (!strcmp((char*)0x82001998, "multiplayer")/*Multiplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(7100);
				T5MP::Scr_ReadFile_FastFile = new detour(0x8245D4C0, T5MP::Scr_ReadFile_FastFile_f);
				T5MP::Scr_GetChecksum = new detour(0x824662F0, T5MP::Scr_GetChecksum_f);
				XNotify("GSC Loader By: Skidful");
			}
			else
			{
				T5MP::Scr_ReadFile_FastFile = new detour(0x8245D4C0, T5MP::Scr_ReadFile_FastFile_f);
				T5MP::Scr_GetChecksum = new detour(0x824662F0, T5MP::Scr_GetChecksum_f);
				XNotify("GSC Loader By: Skidful");
			}
		}
		if (!strcmp((char*)0x820019C0, "multiplayer")/*Singleplayer/Zombies*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(7100);
				T5SP::Scr_ReadFile_FastFile = new detour(0x82426710, T5SP::Scr_ReadFile_FastFile_f);
				T5SP::Scr_GetChecksum = new detour(0x8242F590, T5SP::Scr_GetChecksum_f);
				//T5MP_AssetPointer::DB_FindXAssetHeader = new detour(0x821F0050, T5MP_AssetPointer::DB_FindXAssetHeader_Hook);
				XNotify("GSC Loader By: Skidful");
			}
			else
			{
				T5SP::Scr_ReadFile_FastFile = new detour(0x82426710, T5SP::Scr_ReadFile_FastFile_f);
				T5SP::Scr_GetChecksum = new detour(0x8242F590, T5SP::Scr_GetChecksum_f);
				//T5MP_AssetPointer::DB_FindXAssetHeader = new detour(0x821F0050, T5MP_AssetPointer::DB_FindXAssetHeader_Hook);
				XNotify("GSC Loader By: Skidful");
			}
		}
		break;
	case MW2:
		if (!strcmp((char*)0x82001D38, "multiplayer")/*Multiplayer July 13th*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				IW4_PROTOTYPE_JULY_13TH_MP::FS_FOpenFileReadForThread = (decltype(IW4_PROTOTYPE_JULY_13TH_MP::FS_FOpenFileReadForThread))0x822EC518;
				IW4_PROTOTYPE_JULY_13TH_MP::FS_FileRead = (decltype(IW4_PROTOTYPE_JULY_13TH_MP::FS_FileRead))0x822719B0;
				IW4_PROTOTYPE_JULY_13TH_MP::FS_FileClose = (decltype(IW4_PROTOTYPE_JULY_13TH_MP::FS_FileClose))0x82271B50;

				IW4_PROTOTYPE_JULY_13TH_MP::BeginLoadScripts_d = new detour(0x82296A68, IW4_PROTOTYPE_JULY_13TH_MP::Scr_BeginLoadScripts);
				IW4_PROTOTYPE_JULY_13TH_MP::ReadFile_FastFile_d = new detour(0x82297568, IW4_PROTOTYPE_JULY_13TH_MP::Scr_ReadFile_FastFile_f);
			}
			else
			{
				IW4_PROTOTYPE_JULY_13TH_MP::FS_FOpenFileReadForThread = (decltype(IW4_PROTOTYPE_JULY_13TH_MP::FS_FOpenFileReadForThread))0x822EC518;
				IW4_PROTOTYPE_JULY_13TH_MP::FS_FileRead = (decltype(IW4_PROTOTYPE_JULY_13TH_MP::FS_FileRead))0x822719B0;
				IW4_PROTOTYPE_JULY_13TH_MP::FS_FileClose = (decltype(IW4_PROTOTYPE_JULY_13TH_MP::FS_FileClose))0x82271B50;

				IW4_PROTOTYPE_JULY_13TH_MP::BeginLoadScripts_d = new detour(0x82296A68, IW4_PROTOTYPE_JULY_13TH_MP::Scr_BeginLoadScripts);
				IW4_PROTOTYPE_JULY_13TH_MP::ReadFile_FastFile_d = new detour(0x82297568, IW4_PROTOTYPE_JULY_13TH_MP::Scr_ReadFile_FastFile_f);
			}
		}
		if (!strcmp((char*)0x82042368, "multiplayer")/*Singleplayer July 13th*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				IW4_PROTOTYPE_JULY_13TH_SP::FS_FOpenFileReadForThread = (decltype(IW4_PROTOTYPE_JULY_13TH_SP::FS_FOpenFileReadForThread))0x822CAF58;
				IW4_PROTOTYPE_JULY_13TH_SP::FS_FileRead = (decltype(IW4_PROTOTYPE_JULY_13TH_SP::FS_FileRead))0x822780F8;
				IW4_PROTOTYPE_JULY_13TH_SP::FS_FileClose = (decltype(IW4_PROTOTYPE_JULY_13TH_SP::FS_FileClose))0x82278298;

				IW4_PROTOTYPE_JULY_13TH_SP::BeginLoadScripts_d = new detour(0x82295A30, IW4_PROTOTYPE_JULY_13TH_SP::Scr_BeginLoadScripts);
				IW4_PROTOTYPE_JULY_13TH_SP::ReadFile_FastFile_d = new detour(0x82296528, IW4_PROTOTYPE_JULY_13TH_SP::Scr_ReadFile_FastFile_f);
			}
			else
			{
				IW4_PROTOTYPE_JULY_13TH_SP::FS_FOpenFileReadForThread = (decltype(IW4_PROTOTYPE_JULY_13TH_SP::FS_FOpenFileReadForThread))0x822CAF58;
				IW4_PROTOTYPE_JULY_13TH_SP::FS_FileRead = (decltype(IW4_PROTOTYPE_JULY_13TH_SP::FS_FileRead))0x822780F8;
				IW4_PROTOTYPE_JULY_13TH_SP::FS_FileClose = (decltype(IW4_PROTOTYPE_JULY_13TH_SP::FS_FileClose))0x82278298;

				IW4_PROTOTYPE_JULY_13TH_SP::BeginLoadScripts_d = new detour(0x82295A30, IW4_PROTOTYPE_JULY_13TH_SP::Scr_BeginLoadScripts);
				IW4_PROTOTYPE_JULY_13TH_SP::ReadFile_FastFile_d = new detour(0x82296528, IW4_PROTOTYPE_JULY_13TH_SP::Scr_ReadFile_FastFile_f);
			}
		}
		if (!strcmp((char*)0x82044440, "multiplayer")/*Singleplayer*/)
		{
			if (HasBeenOnDash)
			{
				Sleep(8500);
				IW4SP::FS_FOpenFileReadForThread = (decltype(IW4SP::FS_FOpenFileReadForThread))0x822D38E8;
				IW4SP::FS_FileRead = (decltype(IW4SP::FS_FileRead))0x8227FCB0;
				IW4SP::FS_FileClose = (decltype(IW4SP::FS_FileClose))0x8236B7E8;

				IW4SP::BeginLoadScripts_d = new detour(0x8229D760, IW4SP::Scr_BeginLoadScripts);
				IW4SP::ReadFile_FastFile_d = new detour(0x8229E258, IW4SP::Scr_ReadFile_FastFile_f);

				IW4SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
			else
			{
				IW4SP::FS_FOpenFileReadForThread = (decltype(IW4SP::FS_FOpenFileReadForThread))0x822D38E8;
				IW4SP::FS_FileRead = (decltype(IW4SP::FS_FileRead))0x8227FCB0;
				IW4SP::FS_FileClose = (decltype(IW4SP::FS_FileClose))0x8236B7E8;

				IW4SP::BeginLoadScripts_d = new detour(0x8229D760, IW4SP::Scr_BeginLoadScripts);
				IW4SP::ReadFile_FastFile_d = new detour(0x8229E258, IW4SP::Scr_ReadFile_FastFile_f);

				IW4SP::Cbuf_AddText(0, "loc_warnings 0;loc_warningsAsErrors 0");
			}
		}
		break;
	case COD_CLASSIC:
		if (!strcmp((char*)0x82029820, "multiplyImage")/*Multiplayer*/)
		{
			CODClassicMP::Scr_AddSourceBuffer = new detour(0x820B7300, CODClassicMP::Scr_AddSourceBuffer_Hook);
			CODClassicMP::Scr_GetFunction_Detour = new detour(0x820B5670, CODClassicMP::Custom_Scr_GetFunction);
			//CODClassicMP::Scr_GetMethod_Detour = new detour(0x820B5680, CODClassicMP::Scr_GetMethod_Hook);
		}
		if (!strcmp((char*)0x82027BA4, "multiplyImage")/*Singleplayer*/)
		{
			CODClassicSP::Scr_AddSourceBuffer = new detour(0x820A2CA0, CODClassicSP::Scr_AddSourceBuffer_Hook);
		}
	default:
		goto End;

	Dash:
		if (!DashLoaded)
		{
			if (!HasBeenOnDash)
			{
				HasBeenOnDash = true;
			}
			DashLoaded = true;
		}
		goto End;
		break;
	}
End:
	return;
}
DWORD TitleIDMonitor()
{
	while (!UnloadPlugin)
	{
		if (XamGetCurrentTitleId() != CurrentTitle)
		{
			GameLauncher(XamGetCurrentTitleId());
		}
	}
	return 0;
}
void UnHookGames()
{
	if (XamGetCurrentTitleId() == DASHBOARD)
	{

	}


	else if (XamGetCurrentTitleId() == COD_CLASSIC && !strcmp((char*)0x82027BA4, "multiplyImage")/*Singleplayer*/)
	{
		delete CODClassicSP::Scr_AddSourceBuffer;
	}
	else if (XamGetCurrentTitleId() == COD_CLASSIC && !strcmp((char*)0x82029820, "multiplyImage")/*Multiplayer*/)
	{
		delete CODClassicMP::Scr_AddSourceBuffer;
		delete CODClassicMP::Scr_GetFunction_Detour;
		delete CODClassicMP::Scr_GetMethod_Detour;
	}

	else if (XamGetCurrentTitleId() == WAW_PROTOTYPE && !strcmp((char*)0x82001EF8, "multiplayer")/*Multiplayer March 27th*/)
	{
		delete T4_PROTOTYPE_MARCH_27TH_MP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == WAW_PROTOTYPE && !strcmp((char*)0x82002230, "multiplayer")/*Multiplayer May 11th*/)
	{
		delete T4_PROTOTYPE_MAY_11TH_SP::DB_FindXAssetHeader;
	}

	else if (XamGetCurrentTitleId() == COD2 && !strcmp((char*)0x8205A08C, "ui_multiplayer")/*Singleplayer*/)
	{
		delete IW2SP::DB_FindXAssetHeader_det;
	}
	else if (XamGetCurrentTitleId() == COD2 && !strcmp((char*)0x820410E4, "multiplayer")/*Multiplayer*/)
	{
		delete IW2MP::DB_FindXAssetHeader_d;
		delete IW2MP::Scr_GetMethod_d;
		delete IW2MP::Scr_GetFunction_d;
		delete IW2MP::Dvar_SetVariant_d;
		delete IW2MP::FireWeapon_d;
		delete IW2MP::ClientEndFrame_d;
		delete IW2MP::SetClientDvar_d;
	}

	else if (XamGetCurrentTitleId() == QOS && !strcmp((char*)0x8200236C, "multiplayer")/*Multiplayer*/)
	{
		delete _007MP::DB_FindXAssetHeader_det;
		delete _007MP::Scr_GetFunction_d;
	}
	else if (XamGetCurrentTitleId() == QOS && !strcmp((char*)0x82002168, "multiplayer")/*Singleplayer*/)
	{
		delete _007SP::DB_FindXAssetHeader_det;
	}

	else if (XamGetCurrentTitleId() == BO2 && !strcmp((char*)0x82001D7C, "singleplayer")/*Singleplayer*/)
	{
		delete T6SP::SpawnServer_Hook;
	}
	else if (XamGetCurrentTitleId() == BO2 && !strcmp((char*)0x82003580, "multiplayer")/*Multiplayer/Zombies*/)
	{
		delete T6MP::SpawnServer_Hook;
	}
	else if (XamGetCurrentTitleId() == BO2 && !strcmp((char*)0x82005564, "multiplayer")/*Multiplayer/Zombies*/)
	{
		delete T6DEV::SpawnServer_Hook;
	}

	else if (XamGetCurrentTitleId() == BO3 && !strcmp((char*)0x820F2ED8, "multiplayer")/*Zombies*/)
	{
		delete T7ZM::SpawnServer_Hook;
	}
	else if (XamGetCurrentTitleId() == BO3 && !strcmp((char*)0x820F3028, "multiplayer")/*Multiplayer*/)
	{
		delete T7MP::SpawnServer_Hook;
	}

	else if (XamGetCurrentTitleId() == GHOSTS_PROTOTYPE && !strcmp((char*)0x8215FF28, "ui_multiplayer")/*Multiplayer May 21st*/)
	{
		delete IW6_PROTOTYPE_MAY_21ST::BeginLoadScripts_d;
		delete IW6_PROTOTYPE_MAY_21ST::ReadFile_FastFile_d;
	}
	else if (XamGetCurrentTitleId() == GHOSTS_PROTOTYPE && !strcmp((char*)0x8215D0B8, "ui_multiplayer")/*Multiplayer May 9th*/)
	{
		delete IW6_PROTOTPYE_MAY_9TH::BeginLoadScripts_d;
		delete IW6_PROTOTPYE_MAY_9TH::ReadFile_FastFile_d;
	}
	else if (XamGetCurrentTitleId() == GHOSTS_PROTOTYPE && !strcmp((char*)0x821A8210, "ui_multiplayer")/*Multiplayer July 19th*/)
	{
		delete IW6_PROTOTYPE_JULY_19TH_MP::BeginLoadScripts_d;
		delete IW6_PROTOTYPE_JULY_19TH_MP::ReadFile_FastFile_d;
	}

	else if (XamGetCurrentTitleId() == NX1 && !strcmp((char*)0x820023A0, "multiplayer")/*Multiplayer*/)//NX1 Dev MP
	{
		delete NX1MP::GScr_MapRestart;
		delete NX1MP::BeginLoadScripts_d;
		delete NX1MP::ReadFile_FastFile_d;
	}
	else if (XamGetCurrentTitleId() == NX1 && !strcmp((char*)0x820437CC, "multiplayer")/*Singleplayer*/)//NX1 Dev MP
	{
		delete NX1SP::BeginLoadScripts_d;
		delete NX1SP::ReadFile_FastFile_d;
	}

	else if (XamGetCurrentTitleId() == MW2 && !strcmp((char*)0x82001D38, "multiplayer")/*Multiplayer July 13th*/)
	{
		delete IW4_PROTOTYPE_JULY_13TH_MP::BeginLoadScripts_d;
		delete IW4_PROTOTYPE_JULY_13TH_MP::ReadFile_FastFile_d;
	}
	else if (XamGetCurrentTitleId() == MW2 && !strcmp((char*)0x82042368, "multiplayer")/*Singleplayer July 13th*/)
	{
		delete IW4_PROTOTYPE_JULY_13TH_SP::BeginLoadScripts_d;
		delete IW4_PROTOTYPE_JULY_13TH_SP::ReadFile_FastFile_d;
	}
	else if (XamGetCurrentTitleId() == MW2 && !strcmp((char*)0x82044440, "multiplayer")/*Singleplayer*/)
	{
		delete IW4SP::BeginLoadScripts_d;
		delete IW4SP::ReadFile_FastFile_d;
	}

	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x82032AC4, "multiplayer")/*Multiplayer*/)
	{
		delete IW3MP::DB_FindXAssetHeader;
		IW3MP::g_DisableBuiltins = true;
		Sleep(50);
		delete IW3MP::Scr_GetFunction_d;
	}
	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x82065F64, "multiplayer")/*Singleplayer*/)//COD4 SP
	{
		delete IW3SP::Scr_GetFunction_d;
		delete IW3SP::DB_FindXAssetHeader;
		*(int*)(0x8281B6E4) = 2033;
		*(int*)(0x8281B6E8) = 0xB87B07B2;
	}
	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x8202738C, "multiplayer")/*Multiplayer Prototype May 4th*/)
	{
		delete IW3_PROTOTYPE_MAY_4TH_MP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x8205AD98, "ui_multiplayer")/*Singleplayer Prototype May 4th*/)
	{
		delete IW3_PROTOTYPE_MAY_4TH_SP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x8203A114, "multiplayer")/*Multiplayer Prototype April 11th*/)
	{
		delete IW3_PROTOTYPE_APRIL_11TH_MP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x8203A0A0, "multiplayer")/*Multiplayer Prototype March 23rd*/)
	{
		delete IW3_PROTOTYPE_MARCH_23RD_MP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x820019EC, "multiplayer")/*Multiplayer Prototype June 11th*/)
	{
		delete IW3_PROTOTYPE_JUNE_11TH_MP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == COD4 && !strcmp((char*)0x8203181C, "ui_multiplayer")/*Singleplayer Prototype June 11th*/)
	{
		delete IW3_PROTOTYPE_JUNE_11TH_SP::DB_FindXAssetHeader;
	}

	else if (XamGetCurrentTitleId() == WAW && !strcmp((char*)0x820024CC, "multiplayer")/*Multiplayer*/)//WaW MP
	{
		delete T4MP::DB_FindXAssetHeader;
		delete T4MP::dGetFunc;
	}
	else if (XamGetCurrentTitleId() == WAW && !strcmp((char*)0x8200234C, "multiplayer")/*Singleplayer/Zombies*/)
	{
		delete T4ZM::DB_FindXAssetHeader;
		*(int*)(0x82879F1C) = 0x000039FB;
		*(int*)(0x82879F20) = 0xB78564D1;
	}

	else if (XamGetCurrentTitleId() == MW3 && !strcmp((char*)0x82001458, "multiplayer")/*Multiplayer*/)
	{
		delete IW5MP::GScr_MapRestart;
		delete IW5MP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == MW3 && !strcmp((char*)0x8202DA14, "multiplayer")/*Singleplayer/Spec Ops*/)
	{
		delete IW5SP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == MW3 && !strcmp((char*)0x82001448, "multiplayer")/*MW3 PROTOTYPE OCT 11TH default_mp.xex*/)
	{
		delete IW5MP_PROTOTYPE::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == MW3 && !strcmp((char*)0x82003364, "multiplayer")/*MW3 PROTOTYPE OCT 11TH iw5mp.exe*/)
	{
		delete IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::BeginLoadScripts_d;
		delete IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe::ReadFile_FastFile_d;
	}
	else if (XamGetCurrentTitleId() == MW3 && !strcmp((char*)0x82003364, "multiplayer")/*MW3 PROTOTYPE OCT 11TH iw5sp.exe*/)
	{
		delete IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::BeginLoadScripts_d;
		delete IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe::ReadFile_FastFile_d;
	}

	else if (XamGetCurrentTitleId() == GHOSTS && !strcmp((char*)0x82000C9C, "multiplayer")/*Multiplayer/Extinction*/)
	{
		delete IW6MP::GScr_MapRestart;
		delete IW6MP::HECmd_SetText;
		delete IW6MP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == GHOSTS && !strcmp((char*)0x820364F8, "ui_multiplayer")/*Singleplayer*/)
	{
		delete IW6SP::DB_FindXAssetHeader;
	}
	else if (XamGetCurrentTitleId() == GHOSTS && !strcmp((char*)0x82002B60, "multiplayer")/*Multiplayer August 29th*/)
	{
		delete IW6_PROTOTYPE_AUGUST_29TH_MP::BeginLoadScripts_d;
		delete IW6_PROTOTYPE_AUGUST_29TH_MP::ReadFile_FastFile_d;
	}

	else if (XamGetCurrentTitleId() == AW && !strcmp((char*)0x82037940, "multiplayer")/*Multiplayer/Exo Zombies/Exo Survival*/)
	{
		delete S1MP::GScr_MapRestart;
		delete S1MP::HECmd_SetText;
		delete S1MP::DB_FindXAssetHeader;
		delete S1MP::MT_GetSize;
	}
	else if (XamGetCurrentTitleId() == AW && !strcmp((char*)0x82032848, "ui_multiplayer")/*Singleplayer*/)
	{
		delete S1SP::DB_FindXAssetHeader;
	}

	else if (XamGetCurrentTitleId() == BO1 && !strcmp((char*)0x82001998, "multiplayer")/*Multiplayer*/)
	{
		delete T5MP::Scr_ReadFile_FastFile;
		delete T5MP::Scr_GetChecksum;
	}
	else if (XamGetCurrentTitleId() == BO1 && !strcmp((char*)0x820019C0, "multiplayer")/*Singleplayer/Zombies*/)
	{
		delete T5SP::Scr_ReadFile_FastFile;
		delete T5SP::Scr_GetChecksum;
	}
}
BOOL APIENTRY DllMain(HANDLE hModule, DWORD dwReason, LPVOID lpReserved)
{
	if (dwReason == DLL_PROCESS_ATTACH)
	{
		HANDLE hThread;
		DWORD dwThreadId;
		XNotify("GSC Loader By: Skidful");
		ExCreateThread(&hThread, 0, &dwThreadId, (PVOID)XapiThreadStartup, (LPTHREAD_START_ROUTINE)TitleIDMonitor, 0, 2 | CREATE_SUSPENDED);
		XSetThreadProcessor(hThread, 4);
		SetThreadPriority(hThread, THREAD_PRIORITY_NORMAL);
		ResumeThread(hThread);
		GameLauncher(XamGetCurrentTitleId());
	}
	if (dwReason == DLL_PROCESS_DETACH)
	{
		UnloadPlugin = true;
		UnHookGames();
		Sleep(250);
	}
	return true;
}