#pragma once


namespace T6
{
    struct ScriptParseTree
    {
        const char* name;
        int size;
        unsigned char* buffer;
    };
    enum XAssetType
    {
        XMODELPIECES,
        PHYSPRESET,
        PHYSCONSTRAINTS,
        DESTRUCTIBLEDEF,
        XANIM,
        XMODEL,
        MATERIAL,
        PIXELSHADER,
        TECHNIQUE_SET,
        IMAGE,
        SOUND,
        SOUND_PATCH,
        COL_MAP_SP,
        COL_MAP_MP,
        COMWORLD,
        GAMEWORLD_SP,
        GAMEWORLD_MP,
        MAP_ENTS,
        GFXWORLD,
        LIGHT_DEF,
        UI_MAP,
        FONT,
        FONTICON,
        MENULIST,
        MENU,
        LOCALIZE_ENTRY,
        WEAPON,
        WEAPONDEF,
        WEAPON_VARIANT,
        WEAPON_FULL,
        ATTACHMENT,
        ATTACHMENT_UNIQUE,
        WEAPON_CAMO,
        SNDDRIVER_GLOBALS,
        FX,
        IMPACT_FX,
        AITYPE,
        MPTYPE,
        MPBODY,
        MPHEAD,
        CHARACTER,
        XMODELALIAS,
        RAWFILE,
        STRINGTABLE,
        LEADERBOARD,
        XGLOBALS,
        DDL,
        GLASSES,
        TEXTURELIST,
        EMBLEMSET,
        SCRIPTPARSETREE,
        KEYVALUEPAIRS,
        VEHICLE,
        MEMORYBLOCK,
        ADDON_MAP_ENTS,
        TRACER,
        SKINNEDVERTS,
        QDB,
        SLUG,
        FOOTSTEP_TABLE,
        FOOTSTEPFX_TABLE,
        ZBARRIER,
        STRING,
        ASSETLIST,
        REPORT,
        DEPEND
    };
}
namespace T7
{
    struct ScriptParseTree
    {
        const char* name;
        int size;
        unsigned char* buffer;
    };
    enum XAssetType
    {
        PHYSPRESET,
        PHYSCONSTRAINTS,
        DESTRUCTIBLEDEF,
        XANIM,
        XMODEL,
        XMODELMESH,
        MATERIAL,
        PIXELSHADER,
        TECHSET,
        IMAGE,
        SOUND,
        SOUND_PATCH,
        COL_MAP,
        COM_MAP,
        GAME_MAP,
        MAP_ENTS,
        GFX_MAP,
        LIGHTDEF,
        LENSFLAREDEF,
        UI_MAP,
        FONT,
        FONTICON,
        LOCALIZE,
        WEAPON,
        WEAPONDEF,
        WEAPONVARIANT,
        WEAPONFULL,
        CGMEDIATABLE,
        PLAYERSOUNDTABLE,
        PLAYERFXTABLE,
        SHAREDWEAPONSOUNDS,
        ATTACHMENT,
        ATTACHMENTUNIQUE,
        WEAPONCAMO,
        CUSTOMIZATIONTABLE,
        CUSTOMIZATIONTABLE_FEIMAGES,
        CUSTOMIZATIONTABLECOLOR,
        SNDDRIVERGLOBALS,
        FX,
        FX_ALIAS,
        TAGFX,
        KLF,
        IMPACTSFXTABLE,
        IMPACTSOUNDTABLE,
        PLAYER_CHARACTER,
        AITYPE,
        CHARACTER,
        XMODELALIAS,
        RAWFILE,
        STRINGTABLE,
        STRUCTUREDTABLE,
        LEADERBOARDDEF,
        DDL,
        GLASSES,
        TEXTURELIST,
        SCRIPTPARSETREE,
        KEYVALUEPAIRS,
        VEHICLE,
        ADDON_MAP_ENTS,
        TRACER,
        SKINNEDVERTS,
        SLUG,
        SURFACEFXTABLE,
        SURFACESOUNDDEF,
        FOOTSTEPTABLE,
        ENTITYFXIMPACTS,
        ENTITYSOUNDIMPACTS,
        ZBARRIER,
        VEHICLEFXDEF,
        VEHICLESOUNDDEF,
        TYPEINFO,
        SCRIPTBUNDLE,
        SCRIPTBUNDLELIST,
        RUMBLE,
        BULLETPENETRATION,
        LOCDMGTABLE,
        AIMTABLE
    };
}
namespace T6DEV
{
    struct RawFile
    {
        const char* name;
        int len;
        char* buffer;
    };

    union XAssetHeader
    {
        RawFile* rawfile;
    };

    struct ScriptParseTree
    {
        const char* name;
        int size;
        unsigned char* buffer;
    };
    enum XAssetType
    {   
        RAWFILE = 38,
        SCRIPTPARSETREE = 46
    };
}

struct scr_entref_t
{
	unsigned short entnum;
	unsigned short classnum;
};
struct ScriptFile
{
	const char* name;
	int compressedLen; 
	int len; 
	int bytecodeLen;
	char* buffer;
	char* bytecode;
};
union XAssetHeader
{
	ScriptFile* script;
};
enum he_type_t
{
	HE_TYPE_FREE,
	HE_TYPE_TEXT,
	HE_TYPE_VALUE,
	HE_TYPE_PLAYERNAME,
	HE_TYPE_MATERIAL,
	HE_TYPE_TIMER_DOWN,
	HE_TYPE_TIMER_UP,
	HE_TYPE_TIMER_STATIC,
	HE_TYPE_TENTHS_TIMER_DOWN,
	HE_TYPE_TENTHS_TIMER_UP,
	HE_TYPE_TENTHS_TIMER_STATIC,
	HE_TYPE_CLOCK_DOWN,
	HE_TYPE_CLOCK_UP,
	HE_TYPE_WAYPOINT,
	HE_TYPE_COUNT
};
union hudelem_color_t
{
	struct
	{
		char r;
		char g;
		char b;
		char a;
	};
	int rgba;
	hudelem_color_t(char R, char G, char B, char A)
	{
		this->r = R; this->g = G; this->b = B; this->a = A;
	}
};
struct RawFile
{
	char* Name;
	int len;
	char* Buffer;
};
struct RawFileCompression 
{ 
    char* name; 
    int compressedLen; 
    int len; 
    char* buffer; 
};
struct RawFile_t
{
    char* name;
    int compressedLen;
    int len;
    char* buffer;
};

namespace IW6MP
{
	struct hudelem_s
	{
		he_type_t type;
		float x; 
		float y; 
		float z; 
		int targetEntNum;
		float fontScale; 
		float fromFontScale; 
		int fontScaleStartTime; 
		int fontScaleTime; 
		int font; 
		int alignOrg; 
		int alignScreen;
		hudelem_color_t color; 
		hudelem_color_t fromColor; 
		int fadeStartTime; 
		int fadeTime; 
		int label; 
		int width; 
		int height; 
		int materialIndex;
		int fromWidth;
		int fromHeight;
		int scaleStartTime; 
		int scaleTime; 
		float fromX; 
		float fromY;
		int fromAlignOrg; 
		int fromAlignScreen; 
		int moveStartTime; 
		int moveTime;
		int time;
		int duration;
		float value; 
		int text;
		float sort; 
		hudelem_color_t glowColor; 
		int fxBirthTime;
		int fxLetterTime; 
		int fxDecayStartTime; 
		int fxDecayDuration; 
		int soundID;
		int flags; 
	};
	struct game_hudelem_s
	{
		hudelem_s elem; 
		int clientNum;
		int team;
		int archived; 
		int currentShowInKillcam;
	};
	#define IW6MP_g_hudelems ((game_hudelem_s*)0x83282028)
}
namespace S1MP
{
    struct hudelem_s
    {
        short targetEntNum;//0x0
        short targetEntNum1;//0x2
        unsigned char font;//0x4
        unsigned char alignOrg;//0x5
        unsigned char alignScreen;//0x6
        unsigned char type;//0x7
        float x;//0x8
        float y;//0xC
        float z;//0x10
        float fontScale;//0x14
        float fromFontScale;//0x18
        int fontScaleStartTime;//0x1C
        int fontScaleTime;//0x20
        hudelem_color_t color;//0x24
        hudelem_color_t fromColor;//0x28
        int fadeStartTime;//0x2C
        int fadeTime;//0x30
        short label;//0x34
        short width;//0x36
        short height;//0x38
        short materialIndex;//0x3A
        short fromWidth;//0x3C
        short fromHeight;//0x3E
        float fromX;//0x40
        float fromY;//0x44
        unsigned char fromAlignOrg;//0x48
        unsigned char fromAlignScreen;//0x49
        char pad[2];//0x4A
        int moveStartTime;//0x4C
        int scaleStartTime;//0x50
        short scaleTime;//0x54;
        short moveTime;//0x56
        int time;//0x58
        int duration;//0x5C
        float value;//0x60
        float sort;//0x64
        short text;//0x68
        unsigned char soundID;//0x6A
        unsigned char targetEntBoneId;//0x6B;
        int flags;//0x6C
        hudelem_color_t glowColor;//0x70
        short fxBirthTime;//0x74
        short fxLetterTime;//0x76
        short fxDecayStartTime;//0x78
        short fxDecayDuration;//0x7A
    };//Size: 0x7C

    struct game_hudelem_s
    {
        hudelem_s elem;//0x0
        int clientNum;//0x7C
        int teamNum;//0x80
        int archived;//0x84
        int showInKillcam;//0x88
    };//Size: 0x8C
    #define S1MP_g_hudelems ((game_hudelem_s*)0x8378D000)

    enum Com_GetCurrentCoDPlayMode
    {
        Multiplayer = 0x1,
        ExoSurvival = 0x4,
        ExoZombies = 0x5,
    };
}
namespace NX1MP
{
	struct RawFile_t
	{
		char* name; //0x0
		int compressedLen; //0x4
		int len; //0x8
		char* buffer; //0xC
	};//Size: 0x10
}
namespace T5MP
{
    enum scriptInstance_t
    {
        SCRIPTINSTANCE_SERVER = 0,
        SCRIPTINSTANCE_CLIENT = 1,
        SCRIPT_INSTANCE_MAX = 2
    };

    enum XAssetType
    {
        ASSET_TYPE_XMODELPIECES,
        ASSET_TYPE_PHYSPRESET,
        ASSET_TYPE_PHYSCONSTRAINTS,
        ASSET_TYPE_DESTRUCTIBLEDEF,
        ASSET_TYPE_XANIM,
        ASSET_TYPE_XMODEL,
        ASSET_TYPE_MATERIAL,
        ASSET_TYPE_PIXELSHADER,
        ASSET_TYPE_TECHNIQUE_SET,
        ASSET_TYPE_IMAGE,
        ASSET_TYPE_SOUND,
        ASSET_TYPE_SOUND_PATCH,
        ASSET_TYPE_COL_MAP_SP,
        ASSET_TYPE_COL_MAP_MP,
        ASSET_TYPE_COMWORLD,
        ASSET_TYPE_GAMEWORLD_SP,
        ASSET_TYPE_GAMEWORLD_MP,
        ASSET_TYPE_MAP_ENTS,
        ASSET_TYPE_GFXWORLD,
        ASSET_TYPE_LIGHT_DEF,
        ASSET_TYPE_UI_MAP,
        ASSET_TYPE_FONT,
        ASSET_TYPE_MENULIST,
        ASSET_TYPE_MENU,
        ASSET_TYPE_LOCALIZE_ENTRY,
        ASSET_TYPE_WEAPON,
        ASSET_TYPE_WEAPONDEF,
        ASSET_TYPE_WEAPON_VARIANT,
        ASSET_TYPE_SNDDRIVER_GLOBALS,
        ASSET_TYPE_FX,
        ASSET_TYPE_IMPACT_FX,
        ASSET_TYPE_AITYPE,
        ASSET_TYPE_MPTYPE,
        ASSET_TYPE_MPBODY,
        ASSET_TYPE_MPHEAD,
        ASSET_TYPE_CHARACTER,
        ASSET_TYPE_XMODELALIAS,
        ASSET_TYPE_RAWFILE,
        ASSET_TYPE_STRINGTABLE,
        ASSET_TYPE_PACKINDEX,
        ASSET_TYPE_XGLOBALS,
        ASSET_TYPE_DDL,
        ASSET_TYPE_GLASSES,
        ASSET_TYPE_TEXTURELIST,
        ASSET_TYPE_EMBLEMSET
    };

    struct RawFile
    {
        const char* name; 
        int len; 
        char* buffer;
    };

    union XAssetHeader
    {
        RawFile* rawfile;
    };

    enum DvarSetSource
    {
        DVAR_SOURCE_INTERNAL = 0,
        DVAR_SOURCE_EXTERNAL = 1,
        DVAR_SOURCE_SCRIPT = 2,
        DVAR_SOURCE_DEVGUI = 3
    };

    union DvarLimits
    {
        struct enumeration
        {
            int stringCount;
            const char** strings;
        };
        struct integer
        {
            int min;
            int max;
        };
        struct integer64
        {
            int64_t min;
            int64_t max;
        };
        struct value
        {
            float min;
            float max;
        };
        struct vector
        {
            float min;
            float max;
        };
    };
    enum dvarType_t : int
    {
        DVAR_TYPE_BOOL = 0,
        DVAR_TYPE_FLOAT = 1,
        DVAR_TYPE_FLOAT_2 = 2,
        DVAR_TYPE_FLOAT_3 = 3,
        DVAR_TYPE_FLOAT_4 = 4,
        DVAR_TYPE_INT = 5,
        DVAR_TYPE_ENUM = 6,
        DVAR_TYPE_STRING = 7,
        DVAR_TYPE_COLOR = 8,
        DVAR_TYPE_INT64 = 9,
        DVAR_TYPE_LINEAR_COLOR_RGB = 10,
        DVAR_TYPE_COLOR_XYZ = 11,
        DVAR_TYPE_COUNT = 12
    };
    union DvarValue
    {
        bool enabled;
        int integer;
        unsigned int unsignedInt;
        float value;
        float vector[4];
        const char* string;
        byte color[4];
    };
    struct dvar_s
    {
        const char* name; //0x0
        const char* description; //0x4
        unsigned int hash; //0x8
        unsigned int flags; //0xC
        dvarType_t type; //0x10
        bool modified; //0x14
        bool loadedFromSaveGame; //0x15
        short _pad_16; //0x16
        DvarValue current; //0x18
        DvarValue latched; //0x28
        DvarValue reset; //0x38
        DvarValue saved; //0x48
        DvarLimits domain; //0x58
        dvar_s* hashNext; //0x68
        int _pad_6C; //0x6C
    };
}
namespace T5SP
{
    enum scriptInstance_t
    {
        SCRIPTINSTANCE_SERVER = 0,
        SCRIPTINSTANCE_CLIENT = 1,
        SCRIPT_INSTANCE_MAX = 2
    };

    enum XAssetType
    {
        ASSET_TYPE_XMODELPIECES,
        ASSET_TYPE_PHYSPRESET,
        ASSET_TYPE_PHYSCONSTRAINTS,
        ASSET_TYPE_DESTRUCTIBLEDEF,
        ASSET_TYPE_XANIM,
        ASSET_TYPE_XMODEL,
        ASSET_TYPE_MATERIAL,
        ASSET_TYPE_PIXELSHADER,
        ASSET_TYPE_TECHNIQUE_SET,
        ASSET_TYPE_IMAGE,
        ASSET_TYPE_SOUND,
        ASSET_TYPE_SOUND_PATCH,
        ASSET_TYPE_COL_MAP_SP,
        ASSET_TYPE_COL_MAP_MP,
        ASSET_TYPE_COMWORLD,
        ASSET_TYPE_GAMEWORLD_SP,
        ASSET_TYPE_GAMEWORLD_MP,
        ASSET_TYPE_MAP_ENTS,
        ASSET_TYPE_GFXWORLD,
        ASSET_TYPE_LIGHT_DEF,
        ASSET_TYPE_UI_MAP,
        ASSET_TYPE_FONT,
        ASSET_TYPE_MENULIST,
        ASSET_TYPE_MENU,
        ASSET_TYPE_LOCALIZE_ENTRY,
        ASSET_TYPE_WEAPON,
        ASSET_TYPE_WEAPONDEF,
        ASSET_TYPE_WEAPON_VARIANT,
        ASSET_TYPE_SNDDRIVER_GLOBALS,
        ASSET_TYPE_FX,
        ASSET_TYPE_IMPACT_FX,
        ASSET_TYPE_AITYPE,
        ASSET_TYPE_MPTYPE,
        ASSET_TYPE_MPBODY,
        ASSET_TYPE_MPHEAD,
        ASSET_TYPE_CHARACTER,
        ASSET_TYPE_XMODELALIAS,
        ASSET_TYPE_RAWFILE,
        ASSET_TYPE_STRINGTABLE,
        ASSET_TYPE_PACKINDEX,
        ASSET_TYPE_XGLOBALS,
        ASSET_TYPE_DDL,
        ASSET_TYPE_GLASSES,
        ASSET_TYPE_TEXTURELIST,
        ASSET_TYPE_EMBLEMSET
    };

    struct RawFile
    {
        const char* name; //0x0
        int len; //0x4
        char* buffer; //0x8
    };//Size: 0xC

    union XAssetHeader
    {
        RawFile* rawfile;
    };

    enum DvarSetSource
    {
        DVAR_SOURCE_INTERNAL = 0,
        DVAR_SOURCE_EXTERNAL = 1,
        DVAR_SOURCE_SCRIPT = 2,
        DVAR_SOURCE_DEVGUI = 3
    };

    union DvarLimits
    {
        struct enumeration
        {
            int stringCount;
            const char** strings;
        };
        struct integer
        {
            int min;
            int max;
        };
        struct integer64
        {
            int64_t min;
            int64_t max;
        };
        struct value
        {
            float min;
            float max;
        };
        struct vector
        {
            float min;
            float max;
        };
    };
    enum dvarType_t : int
    {
        DVAR_TYPE_BOOL = 0,
        DVAR_TYPE_FLOAT = 1,
        DVAR_TYPE_FLOAT_2 = 2,
        DVAR_TYPE_FLOAT_3 = 3,
        DVAR_TYPE_FLOAT_4 = 4,
        DVAR_TYPE_INT = 5,
        DVAR_TYPE_ENUM = 6,
        DVAR_TYPE_STRING = 7,
        DVAR_TYPE_COLOR = 8,
        DVAR_TYPE_INT64 = 9,
        DVAR_TYPE_LINEAR_COLOR_RGB = 10,
        DVAR_TYPE_COLOR_XYZ = 11,
        DVAR_TYPE_COUNT = 12
    };
    union DvarValue
    {
        bool enabled;
        int integer;
        unsigned int unsignedInt;
        float value;
        float vector[4];
        const char* string;
        byte color[4];
    };
    struct dvar_s
    {
        const char* name; //0x0
        const char* description; //0x4
        unsigned int hash; //0x8
        unsigned int flags; //0xC
        dvarType_t type; //0x10
        bool modified; //0x14
        bool loadedFromSaveGame; //0x15
        short _pad_16; //0x16
        DvarValue current; //0x18
        DvarValue latched; //0x28
        DvarValue reset; //0x38
        DvarValue saved; //0x48
        DvarLimits domain; //0x58
        dvar_s* hashNext; //0x68
        int _pad_6C; //0x6C
    };
}
namespace IW3MP
{
    enum XAssetType
    {
        ASSET_TYPE_XMODELPIECES,
        ASSET_TYPE_PHYSPRESET,
        ASSET_TYPE_XANIMPARTS,
        ASSET_TYPE_XMODEL,
        ASSET_TYPE_MATERIAL,
        ASSET_TYPE_PIXELSHADER,
        ASSET_TYPE_TECHNIQUE_SET,
        ASSET_TYPE_IMAGE,
        ASSET_TYPE_SOUND,
        ASSET_TYPE_SOUND_CURVE,
        ASSET_TYPE_LOADED_SOUND,
        ASSET_TYPE_COL_MAP_SP,
        ASSET_TYPE_COL_MAP_MP,
        ASSET_TYPE_COMWORLD,
        ASSET_TYPE_GAMEWORLD_SP,
        ASSET_TYPE_GAMEWORLD_MP,
        ASSET_TYPE_MAP_ENTS,
        ASSET_TYPE_GFXWORLD,
        ASSET_TYPE_LIGHT_DEF,
        ASSET_TYPE_UI_MAP,
        ASSET_TYPE_FONT,
        ASSET_TYPE_MENULIST,
        ASSET_TYPE_MENU,
        ASSET_TYPE_LOCALIZE_ENTRY,
        ASSET_TYPE_WEAPON,
        ASSET_TYPE_SNDDRIVER_GLOBALS,
        ASSET_TYPE_FX,
        ASSET_TYPE_IMPACT_FX,
        ASSET_TYPE_AITYPE,
        ASSET_TYPE_MPTYPE,
        ASSET_TYPE_CHARACTER,
        ASSET_TYPE_XMODELALIAS,
        ASSET_TYPE_RAWFILE,
        ASSET_TYPE_STRINGTABLE
    };
    enum MapType
    {
        MAPTYPE_NONE = 0,
        MAPTYPE_INVALID1 = 1,
        MAPTYPE_INVALID2 = 2,
        MAPTYPE_2D = 3,
        MAPTYPE_3D = 4,
        MAPTYPE_CUBE = 5,
        MAPTYPE_COUNT
    };
    union GfxTexture
    {
        D3DBaseTexture* basemap;
        D3DTexture* map;
        D3DVolumeTexture* volmap;
        D3DCubeTexture* cubemap;
    };
    struct CardMemory
    {
        int platform;
    };
    struct GfxImage
    {
        MapType mapType; //0x0
        GfxTexture texture; //0x4
        char semantic; //0x8
        char _padding1[3]; //0x9
        CardMemory cardMemory; //0xC
        unsigned short width; //0x10
        unsigned short height; //0x12
        unsigned short depth; //0x14
        char category; //0x16
        char _padding2; //0x17
        char* pixels; //0x18
        unsigned int baseSize; //0x1C
        unsigned short streamSlot; //0x20
        bool streaming; //0x22
        char _padding3; //0x23
        const char* name; //0x24
    };
}
namespace IW2MP
{
    struct hudelem_s
    {
        int type;         
        float x;          
        float y;          
        float z;          
        float fontScale;  
        char pad_14[0x0C];
        int materialIndex;
        char pad_24[0x10];
        int unk_34;       
        int unk_38;       
        int unk_3C;       
        int unk_40;       
        int unk_44;       
        int unk_48;       
        int unk_4C;       
        float unk_50;     
        float unk_54;     
        int unk_58;       
        int unk_5C;       
        char pad_60[0x08];
        int unk_68;       
        int unk_6C;       
        float unk_70;     
        int text;         
        float unk_78;     
        char pad_7C[0x04];
    };                    

    struct game_hudelem_s
    {
        hudelem_s elem;   
        int clientNum;    
        int teamNum;      
        int showInKillcam;
    };
    #define IW2MP_g_hudelems ((game_hudelem_s*)0x83653480)
}