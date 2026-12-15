#pragma once
#define Symbol(Name, Offset) static Name##_t Name = Name##_t(Offset)

namespace IW2MP
{
	typedef int(__fastcall* SetConfigStringValue_t)(char** slot, const char* val);
	Symbol(SetConfigStringValue, 0x8230DA88);
}
namespace _007MP
{
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();
	typedef int (*Scr_GetInt_t)(int num);
	typedef int (*Scr_AddInt_t)(int num);
	typedef const char* (*Scr_AddString_t)(const char* string);
	typedef float (*Scr_AddFloat_t)(float num);

	Symbol(Scr_GetString, 0x82284430);//
	Symbol(Scr_GetNumParam, 0x8227FBB8);//
	Symbol(Scr_GetInt, 0x82283F08);//
	Symbol(Scr_AddInt, 0x8227FBC8);//
	Symbol(Scr_AddString, 0x82210F28);
	Symbol(Scr_AddFloat, 0x8227FC48);//
}
namespace IW3MP
{
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();
	typedef int (*Scr_GetInt_t)(int num);
	typedef int (*Scr_AddInt_t)(int num);
	typedef const char* (*Scr_AddString_t)(const char* string);
	typedef float (*Scr_AddFloat_t)(float num);
	typedef void (*Scr_MakeArray_t)();
	typedef void (*Scr_AddArray_t)();
	typedef void (*SV_SpawnServer_t)(const char* mapname, const char* gametype, int cheats, int restart);
	typedef DWORD(*_DB_FindXAssetHeader_t)(XAssetType type, const char* name);

	Symbol(Scr_GetString, 0x82211390);
	Symbol(Scr_GetNumParam, 0x8220F3E0);
	Symbol(Scr_GetInt, 0x8225BBBB);
	Symbol(Scr_AddInt, 0x822111C0);
	Symbol(Scr_AddString, 0x82210F28);
	Symbol(Scr_AddFloat, 0x82211148);
	Symbol(Scr_MakeArray, 0x82210CA0);
	Symbol(Scr_AddArray, 0x82210538);
	Symbol(SV_SpawnServer, 0x82202B50);
	Symbol(_DB_FindXAssetHeader, 0x822A0298);
}
namespace IW3SP
{
	//typedef unsigned int(*Scr_GetNumParam_t)();
	typedef void (*Cbuf_AddText_t)(int clientNum, const char* command);
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef int (*Scr_GetInt_t)(int num);
	typedef int (*Scr_AddInt_t)(int num);
	typedef const char* (*Scr_AddString_t)(const char* string);
	typedef float (*Scr_AddFloat_t)(float num);
	typedef void (*Scr_MakeArray_t)();
	typedef void (*Scr_AddArray_t)();

	//Symbol(Scr_GetNumParam, 0x830F0C44);
	Symbol(Scr_AddString, 0x821B3020);
	Symbol(Scr_AddFloat, 0x821B3240);
	Symbol(Scr_MakeArray, 0x821B2D98);
	Symbol(Scr_AddArray, 0x821B2640);
	Symbol(Scr_AddInt, 0x821B32B8);
	Symbol(Scr_GetInt, 0x821B1E18);
	Symbol(Scr_GetString, 0x821B3488);
	Symbol(Cbuf_AddText, 0x821DE9D8);
}
namespace T5MP
{
	typedef XAssetHeader(*DB_FindXAssetHeader_t)(XAssetType type, const char* name, bool errorIfMissing, int waitTime);
	Symbol(DB_FindXAssetHeader, 0x82286370);

	typedef const char* (*Com_GetExtensionSubString_t)(const char* filename);
	Symbol(Com_GetExtensionSubString, 0x823EE110);

	typedef unsigned int (*Hunk_AllocateTempMemoryHigh_t)(int size);
	Symbol(Hunk_AllocateTempMemoryHigh, 0x823DCEA8);

	typedef dvar_s* (*Dvar_FindVar_t)(const char* dvarName);
	Symbol(Dvar_FindVar, 0x823E2818);
}
namespace T4SP
{
	typedef void (*Cbuf_AddText_t)(int clientNum, const char* command);
	Symbol(Cbuf_AddText, 0x8224D8E0);
}
namespace T6SP
{
	typedef DWORD(*DB_FindXAssetHeader_t)(T6::XAssetType Type, const char* Name, bool errorIfMissing, int waitTime);
	Symbol(DB_FindXAssetHeader, 0x82223660);
}
namespace T6MP
{
	typedef DWORD(*DB_FindXAssetHeader_t)(T6::XAssetType Type, const char* Name, bool errorIfMissing, int waitTime);
	Symbol(DB_FindXAssetHeader, 0x822CAE50);//0x823A4F70


	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();

	Symbol(Scr_GetString, 0x82543C28);
	Symbol(Scr_GetNumParam, 0x8253D740);

	//Scr_GetNumParam = 8253D740;
	//GScr_MapRestart = 8236C0A8;
	//Scr_GetString = 82543C28;
}
namespace T6DEV
{
	//typedef DWORD(*DB_FindXAssetHeader_t)(T6DEV::XAssetType Type, const char* Name, bool errorIfMissing, int waitTime);
	//Symbol(DB_FindXAssetHeader, 0x823A4F70);

	typedef const char* (*Com_GetExtensionSubString_t)(const char* filename);
	Symbol(Com_GetExtensionSubString, 0x825FD288);

	typedef unsigned int (*Hunk_AllocateTempMemoryHigh_t)(int size);
	Symbol(Hunk_AllocateTempMemoryHigh, 0x825D4000);
}
namespace T7ZM
{
	typedef DWORD(*DB_FindXAssetHeader_t)(T7::XAssetType Type, const char* Name, bool errorIfMissing, int waitTime);
	Symbol(DB_FindXAssetHeader, 0x82323E90);//MP //0x82312BF8
}
namespace T7MP
{
	typedef DWORD(*DB_FindXAssetHeader_t)(T7::XAssetType Type, const char* Name, bool errorIfMissing, int waitTime);
	Symbol(DB_FindXAssetHeader, 0x82328110);
}
namespace IW5MP
{
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();

	Symbol(PMem_AllocFromSource_NoDebug, 0x823335F0);
	Symbol(Scr_GetString, 0x822BF108);
	Symbol(Scr_GetNumParam, 0x822BFA70);
}
namespace IW5SP
{
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();

	Symbol(PMem_AllocFromSource_NoDebug, 0x82309428);
	Symbol(Scr_GetString, 0x822BC218);
	Symbol(Scr_GetNumParam, 0x822BCB80);
}
namespace IW6MP
{
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();
	typedef void(*SV_SetConfigString_t)(unsigned int index, const char* val);
	typedef game_hudelem_s* (*HudElem_Alloc_t)(int clientNum, int teamNum);
	typedef int(*G_LocalizedStringIndex_t)(const char* Name);
	typedef int(*G_FindConfigstringIndex_t)(const char* name, int start, unsigned int max, const int create, const char* errormsg);
	typedef int(*Com_GetCurrentCoDPlayMode_t)();

	Symbol(PMem_AllocFromSource_NoDebug, 0x8256BE30);
	Symbol(Scr_GetString, 0x8249C6B0);
	Symbol(Scr_GetNumParam, 0x8249CED0);
	Symbol(SV_SetConfigString, 0x824DBD60);
	Symbol(HudElem_Alloc, 0x823EBB10);
	Symbol(G_LocalizedStringIndex, 0x8215FEB8);
	Symbol(G_FindConfigstringIndex, 0x8215DB68);
	Symbol(Com_GetCurrentCoDPlayMode, 0x8256E938);
}
namespace IW6SP
{
	//824571E0
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);
	Symbol(PMem_AllocFromSource_NoDebug, 0x824571E0);
}
namespace S1MP
{
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();
	typedef void(*SV_SetConfigString_t)(unsigned int index, const char* val);
	typedef bool(*Dvar_GetBool_t)(const char* dvarName);

	Symbol(PMem_AllocFromSource_NoDebug, 0x8235FF40);
	Symbol(Scr_GetString, 0x82425580);
	Symbol(Scr_GetNumParam, 0x82423B58);
	Symbol(SV_SetConfigString, 0x823E1A10);
	Symbol(Dvar_GetBool, 0x82364D40);
}
namespace S1SP
{
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);
	Symbol(PMem_AllocFromSource_NoDebug, 0x824B2FF8);
}
namespace IW6_PROTOTYPE_MAY_21ST {
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);

	Symbol(PMem_AllocFromSource_NoDebug, 0x824C26F8);
}
namespace T5SP
{
	typedef XAssetHeader(*DB_FindXAssetHeader_t)(XAssetType type, const char* name, bool errorIfMissing, int waitTime);
	Symbol(DB_FindXAssetHeader, 0x821F0050);

	typedef const char* (*Com_GetExtensionSubString_t)(const char* filename);
	Symbol(Com_GetExtensionSubString, 0x823851A0);

	typedef unsigned int (*Hunk_AllocateTempMemoryHigh_t)(int size);
	Symbol(Hunk_AllocateTempMemoryHigh, 0x823733E8);

	typedef dvar_s* (*Dvar_FindVar_t)(const char* dvarName);
	Symbol(Dvar_FindVar, 0x823796F8);
}
namespace NX1MP
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	typedef char* (*Scr_GetString_t)(unsigned int index);
	typedef unsigned int(*Scr_GetNumParam_t)();
	typedef int (*Scr_GetInt_t)(int num);
	typedef int (*Scr_AddInt_t)(int num);
	typedef const char* (*Scr_AddString_t)(const char* string);
	typedef float (*Scr_AddFloat_t)(float num);
	typedef void (*Scr_MakeArray_t)();
	typedef void (*Scr_AddArray_t)();

	Symbol(Scr_GetString, 0x82312BF8);
	Symbol(Scr_GetNumParam, 0x8230E0E8);
	Symbol(Scr_GetInt, 0x82312630);
	Symbol(Scr_AddInt, 0x8230E140);
	Symbol(Scr_AddString, 0x8230E358);
	Symbol(Scr_AddFloat, 0x8230E188);
	Symbol(Scr_MakeArray, 0x8230E518);
	Symbol(Scr_AddArray, 0x8230E560);
	Symbol(Scr_AddSourceBufferInternal, 0x822FEFB8);
}
namespace IW3_PROTOTYPE_MAY_4TH_MP
{
	typedef void (*Cbuf_AddText_t)(int clientNum, const char* command);
	Symbol(Cbuf_AddText, 0x82178810);
}
namespace IW4_PROTOTYPE_JULY_13TH_MP
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);

	Symbol(Scr_AddSourceBufferInternal, 0x822975E0);
}
namespace IW4_PROTOTYPE_JULY_13TH_SP
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);

	Symbol(Scr_AddSourceBufferInternal, 0x822965A0);
}
namespace NX1SP
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	typedef void* (*Cbuf_AddText_t)(int clientNum, const char* command);
	Symbol(Scr_AddSourceBufferInternal, 0x8230E268);
	Symbol(Cbuf_AddText, 0x822E9610);
}
namespace IW4SP
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	typedef void* (*Cbuf_AddText_t)(int clientNum, const char* command);
	Symbol(Scr_AddSourceBufferInternal, 0x8229E2D0);
	Symbol(Cbuf_AddText, 0x8227CF90);
}
namespace IW6_PROTOTPYE_MAY_9TH
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	Symbol(Scr_AddSourceBufferInternal, 0x82711AC8);
}
namespace IW6_PROTOTYPE_MAY_21ST
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	Symbol(Scr_AddSourceBufferInternal, 0x827184E8);


	typedef void* LZX_CONTEXT;
	typedef unsigned int(__fastcall* XMemGetDecompressionContextSizeLzx_t)(const void* params, unsigned long unknown);
	typedef int(__fastcall* XMemInitializeDecompressionContextLzx_t)(const void* params, unsigned long unknown, void* context, unsigned long contextSize);
	typedef void(__fastcall* XMemDestroyDecompressionContextLzx_t)(void* context);
	typedef int(__fastcall* XMemDecompressLzx_t)(void* context, void* output, unsigned long* outputSize, const void* input, unsigned long inputSize);

	Symbol(XMemGetDecompressionContextSizeLzx, 0x82B4B360);
	Symbol(XMemInitializeDecompressionContextLzx, 0x82B4B310);
	Symbol(XMemDestroyDecompressionContextLzx, 0x82B4B358);
	Symbol(XMemDecompressLzx, 0x82B4B3C8);

}
namespace IW6_PROTOTYPE_JULY_19TH_MP
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	Symbol(Scr_AddSourceBufferInternal, 0x8278BEB0);
}
namespace IW6_PROTOTYPE_AUGUST_29TH_MP
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	Symbol(Scr_AddSourceBufferInternal, 0x827AE870);
}
namespace IW5MP_PROTOTYPE
{
	typedef char* (*PMem_AllocFromSource_NoDebug_t)(unsigned int size, unsigned int alignment, unsigned int type, int source);
	Symbol(PMem_AllocFromSource_NoDebug, 0x8232B948);
}
namespace IW5MP_PROTOTYPE_OCT_11TH_MP_iw5mp_exe
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	Symbol(Scr_AddSourceBufferInternal, 0x8253AA88);
}
namespace IW5SP_PROTOTYPE_OCT_11TH_SP_iw5sp_exe
{
	typedef void* (*Scr_AddSourceBufferInternal_t)(const char* extFilename, const char* codePos, char* sourceBuf, int len, bool doEolFixup, bool archive, bool newBuffer);
	Symbol(Scr_AddSourceBufferInternal, 0x8251F480);
}