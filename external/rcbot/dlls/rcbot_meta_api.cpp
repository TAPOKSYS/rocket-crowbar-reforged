/*
 *    This file is part of RCBot.
 *
 *    RCBot by Paul Murphy adapted from botman's template 3.
 *
 *    RCBot is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    RCBot is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with RCBot; if not, write to the Free Software Foundation,
 *    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *    In addition, as a special exception, the author gives permission to
 *    link the code of this program with the Half-Life Game Engine ("HL
 *    Engine") and Modified Game Libraries ("MODs") developed by Valve,
 *    L.L.C ("Valve").  You must obey the GNU General Public License in all
 *    respects for all of the code used other than the HL Engine and MODs
 *    from Valve.  If you modify this file, you may extend this exception
 *    to your version of the file, but you are not obligated to do so.  If
 *    you do not wish to do so, delete this exception statement from your
 *    version.
 *
 */

#ifdef RCBOT_META_BUILD

#include "extdll.h"
#include "h_export_meta.h"
#include "meta_api.h"
#include "bot_const.h"
#include "bot.h"

#include "studio.h"

#include "engine.h"

meta_globals_t* gpMetaGlobals;

extern cvar_t bot_ver_cvar;
extern cvar_t bot_eagle_laser_cvar;
enginefuncs_t g_engfuncs;
globalvars_t* gpGlobals;

int debug_engine;
char* g_argv;

enginefuncs_t meta_engfuncs =
{
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,

	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,
	nullptr,

	nullptr,

	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,
	nullptr,

	nullptr,

	nullptr,
	nullptr,

	nullptr,

	nullptr,

	nullptr,

	nullptr,
	nullptr,

	nullptr,
};

gamedll_funcs_t* gpGamedllFuncs;
mutil_funcs_t* gpMetaUtilFuncs;

META_FUNCTIONS gMetaFunctionTable =
{
	nullptr,
	nullptr,
		GetEntityAPI2,
	nullptr,
	nullptr,
	nullptr,
		GetEngineFunctions,
		nullptr
};

plugin_info_t Plugin_info = {
	META_INTERFACE_VERSION,
		BOT_NAME,
		BOT_VER,
		__DATE__,
		BOT_AUTHOR,
		BOT_WEBSITE,
		BOT_DBG_MSG_TAG,
		PT_STARTUP,
		PT_NEVER,
};

extern CBotGlobals gBotGlobals;

#if defined(_WIN32) && !defined(__CYGWIN__)
bool WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
	if (fdwReason == DLL_PROCESS_DETACH)
	{
		gBotGlobals.FreeGlobalMemory();
	}

	return true;
}
#else
void _fini()
{
	gBotGlobals.FreeGlobalMemory();
}
#endif

C_DLLEXPORT int Meta_Query(char* interfaceVersion, plugin_info_t** plinfo, mutil_funcs_t* pMetaUtilFuncs)
{

	gpMetaUtilFuncs = pMetaUtilFuncs;
	*plinfo = &Plugin_info;

	if (std::strcmp(interfaceVersion, Plugin_info.ifvers) != 0)
	{
		int mmajor = 0, mminor = 0, pmajor = 0, pminor = 0;

		LOG_CONSOLE(PLID, "%s: meta-interface version mismatch (metamod: %s, %s: %s)", Plugin_info.name, interfaceVersion, Plugin_info.name, Plugin_info.ifvers);
		LOG_MESSAGE(PLID, "%s: meta-interface version mismatch (metamod: %s, %s: %s)", Plugin_info.name, interfaceVersion, Plugin_info.name, Plugin_info.ifvers);

		std::sscanf(interfaceVersion, "%d:%d", &mmajor, &mminor);
		std::sscanf(META_INTERFACE_VERSION, "%d:%d", &pmajor, &pminor);

		if (pmajor > mmajor || pmajor == mmajor && pminor > mminor)
		{
			LOG_CONSOLE(PLID, "metamod version is too old for this plugin; update metamod");
			LOG_ERROR(PLID, "metamod version is too old for this plugin; update metamod");
			return 0;
		}

		if (pmajor < mmajor)
		{
			LOG_CONSOLE(PLID, "metamod version is incompatible with this plugin; please find a newer version of this plugin");
			LOG_ERROR(PLID, "metamod version is incompatible with this plugin; please find a newer version of this plugin");
			return 0;
		}
	}

	return 1;
}

C_DLLEXPORT int Meta_Attach(PLUG_LOADTIME now, META_FUNCTIONS* pFunctionTable, meta_globals_t* pMGlobals, gamedll_funcs_t* pGamedllFuncs)
{

	if (now > Plugin_info.loadable)
	{
		LOG_CONSOLE(PLID, "%s: plugin NOT attaching (can't load plugin right now)", Plugin_info.name);
		LOG_ERROR(PLID, "%s: plugin NOT attaching (can't load plugin right now)", Plugin_info.name);
		return 0;
	}

	if (pFunctionTable == nullptr)
	{
		BotMessage(nullptr, 2, "Err: Received NULL pFunctionTable from Metamod... not my fault... check running plugins!!!");
		return 0;
	}

	gpMetaGlobals = pMGlobals;
	std::memcpy(pFunctionTable, &gMetaFunctionTable, sizeof(META_FUNCTIONS));
	gpGamedllFuncs = pGamedllFuncs;

	LOG_CONSOLE(PLID, "%s: plugin attaching", Plugin_info.name);
	LOG_MESSAGE(PLID, "%s: plugin attaching", Plugin_info.name);

	CVAR_REGISTER(&bot_ver_cvar);
	CVAR_REGISTER(&bot_eagle_laser_cvar);







	REG_SVR_COMMAND(BOT_COMMAND_ACCESS, RCBot_ServerCommand);

	return 1;
}

C_DLLEXPORT int Meta_Detach(const PLUG_LOADTIME now, const PL_UNLOAD_REASON reason)
{

	if (now > Plugin_info.unloadable && reason != PNL_CMD_FORCED)
	{
		LOG_CONSOLE(PLID, "%s: plugin NOT detaching (can't unload plugin right now)", Plugin_info.name);
		LOG_ERROR(PLID, "%s: plugin NOT detaching (can't unload plugin right now)", Plugin_info.name);
		return 0;
	}

	gBotGlobals.FreeGlobalMemory();

	return 1;
}

C_DLLEXPORT int GetEngineFunctions(enginefuncs_t* pengfuncsFromEngine, int* interfaceVersion)
{


	meta_engfuncs.pfnCmd_Args = pfnCmd_Args;
	meta_engfuncs.pfnCmd_Argv = pfnCmd_Argv;
	meta_engfuncs.pfnCmd_Argc = pfnCmd_Argc;
	meta_engfuncs.pfnPrecacheModel = pfnPrecacheModel;
	meta_engfuncs.pfnPrecacheSound = pfnPrecacheSound;
	meta_engfuncs.pfnSetModel = pfnSetModel;
	meta_engfuncs.pfnModelIndex = pfnModelIndex;
	meta_engfuncs.pfnModelFrames = pfnModelFrames;
	meta_engfuncs.pfnSetSize = pfnSetSize;
	meta_engfuncs.pfnChangeLevel = pfnChangeLevel;
	meta_engfuncs.pfnGetSpawnParms = pfnGetSpawnParms;
	meta_engfuncs.pfnSaveSpawnParms = pfnSaveSpawnParms;
	meta_engfuncs.pfnVecToYaw = pfnVecToYaw;
	meta_engfuncs.pfnVecToAngles = pfnVecToAngles;
	meta_engfuncs.pfnMoveToOrigin = pfnMoveToOrigin;
	meta_engfuncs.pfnChangeYaw = pfnChangeYaw;
	meta_engfuncs.pfnChangePitch = pfnChangePitch;
	meta_engfuncs.pfnFindEntityByString = pfnFindEntityByString;
	meta_engfuncs.pfnGetEntityIllum = pfnGetEntityIllum;
	meta_engfuncs.pfnFindEntityInSphere = pfnFindEntityInSphere;
	meta_engfuncs.pfnFindClientInPVS = pfnFindClientInPVS;
	meta_engfuncs.pfnEntitiesInPVS = pfnEntitiesInPVS;
	meta_engfuncs.pfnMakeVectors = pfnMakeVectors;
	meta_engfuncs.pfnAngleVectors = pfnAngleVectors;
	meta_engfuncs.pfnCreateEntity = pfnCreateEntity;
	meta_engfuncs.pfnRemoveEntity = pfnRemoveEntity;
	meta_engfuncs.pfnCreateNamedEntity = pfnCreateNamedEntity;
	meta_engfuncs.pfnMakeStatic = pfnMakeStatic;
	meta_engfuncs.pfnEntIsOnFloor = pfnEntIsOnFloor;
	meta_engfuncs.pfnDropToFloor = pfnDropToFloor;
	meta_engfuncs.pfnWalkMove = pfnWalkMove;
	meta_engfuncs.pfnSetOrigin = pfnSetOrigin;
	meta_engfuncs.pfnEmitSound = pfnEmitSound;
	meta_engfuncs.pfnEmitAmbientSound = pfnEmitAmbientSound;
	meta_engfuncs.pfnTraceLine = pfnTraceLine;
	meta_engfuncs.pfnTraceToss = pfnTraceToss;
	meta_engfuncs.pfnTraceMonsterHull = pfnTraceMonsterHull;
	meta_engfuncs.pfnTraceHull = pfnTraceHull;
	meta_engfuncs.pfnTraceModel = pfnTraceModel;
	meta_engfuncs.pfnTraceTexture = pfnTraceTexture;
	meta_engfuncs.pfnTraceSphere = pfnTraceSphere;
	meta_engfuncs.pfnGetAimVector = pfnGetAimVector;
	meta_engfuncs.pfnServerCommand = pfnServerCommand;
	meta_engfuncs.pfnServerExecute = pfnServerExecute;

	meta_engfuncs.pfnClientCommand = pfnClientCommand;

	meta_engfuncs.pfnParticleEffect = pfnParticleEffect;
	meta_engfuncs.pfnLightStyle = pfnLightStyle;
	meta_engfuncs.pfnDecalIndex = pfnDecalIndex;
	meta_engfuncs.pfnPointContents = pfnPointContents;
	meta_engfuncs.pfnMessageBegin = pfnMessageBegin;
	meta_engfuncs.pfnMessageEnd = pfnMessageEnd;
	meta_engfuncs.pfnWriteByte = pfnWriteByte;
	meta_engfuncs.pfnWriteChar = pfnWriteChar;
	meta_engfuncs.pfnWriteShort = pfnWriteShort;
	meta_engfuncs.pfnWriteLong = pfnWriteLong;
	meta_engfuncs.pfnWriteAngle = pfnWriteAngle;
	meta_engfuncs.pfnWriteCoord = pfnWriteCoord;
	meta_engfuncs.pfnWriteString = pfnWriteString;
	meta_engfuncs.pfnWriteEntity = pfnWriteEntity;
	meta_engfuncs.pfnCVarRegister = pfnCVarRegister;
	meta_engfuncs.pfnCVarGetFloat = pfnCVarGetFloat;
	meta_engfuncs.pfnCVarGetString = pfnCVarGetString;
	meta_engfuncs.pfnCVarSetFloat = pfnCVarSetFloat;
	meta_engfuncs.pfnCVarSetString = pfnCVarSetString;
	meta_engfuncs.pfnPvAllocEntPrivateData = pfnPvAllocEntPrivateData;
	meta_engfuncs.pfnPvEntPrivateData = pfnPvEntPrivateData;
	meta_engfuncs.pfnFreeEntPrivateData = pfnFreeEntPrivateData;
	meta_engfuncs.pfnSzFromIndex = pfnSzFromIndex;
	meta_engfuncs.pfnAllocString = pfnAllocString;
	meta_engfuncs.pfnGetVarsOfEnt = pfnGetVarsOfEnt;
	meta_engfuncs.pfnPEntityOfEntOffset = pfnPEntityOfEntOffset;
	meta_engfuncs.pfnEntOffsetOfPEntity = pfnEntOffsetOfPEntity;
	meta_engfuncs.pfnIndexOfEdict = pfnIndexOfEdict;
	meta_engfuncs.pfnPEntityOfEntIndex = pfnPEntityOfEntIndex;
	meta_engfuncs.pfnFindEntityByVars = pfnFindEntityByVars;
	meta_engfuncs.pfnGetModelPtr = pfnGetModelPtr;
	meta_engfuncs.pfnRegUserMsg = pfnRegUserMsg;
	meta_engfuncs.pfnAnimationAutomove = pfnAnimationAutomove;
	meta_engfuncs.pfnGetBonePosition = pfnGetBonePosition;
	meta_engfuncs.pfnFunctionFromName = pfnFunctionFromName;
	meta_engfuncs.pfnNameForFunction = pfnNameForFunction;
	meta_engfuncs.pfnClientPrintf = pfnClientPrintf;
	meta_engfuncs.pfnServerPrint = pfnServerPrint;
	meta_engfuncs.pfnGetAttachment = pfnGetAttachment;
	meta_engfuncs.pfnCRC32_Init = pfnCRC32_Init;
	meta_engfuncs.pfnCRC32_ProcessBuffer = pfnCRC32_ProcessBuffer;
	meta_engfuncs.pfnCRC32_ProcessByte = pfnCRC32_ProcessByte;
	meta_engfuncs.pfnCRC32_Final = pfnCRC32_Final;
	meta_engfuncs.pfnRandomLong = pfnRandomLong;
	meta_engfuncs.pfnRandomFloat = pfnRandomFloat;
	meta_engfuncs.pfnSetView = pfnSetView;
	meta_engfuncs.pfnTime = pfnTime;
	meta_engfuncs.pfnCrosshairAngle = pfnCrosshairAngle;
	meta_engfuncs.pfnLoadFileForMe = pfnLoadFileForMe;
	meta_engfuncs.pfnFreeFile = pfnFreeFile;
	meta_engfuncs.pfnEndSection = pfnEndSection;
	meta_engfuncs.pfnCompareFileTime = pfnCompareFileTime;
	meta_engfuncs.pfnGetGameDir = pfnGetGameDir;
	meta_engfuncs.pfnCvar_RegisterVariable = pfnCvar_RegisterVariable;
	meta_engfuncs.pfnFadeClientVolume = pfnFadeClientVolume;
	meta_engfuncs.pfnSetClientMaxspeed = pfnSetClientMaxspeed;
	meta_engfuncs.pfnCreateFakeClient = pfnCreateFakeClient;
	meta_engfuncs.pfnRunPlayerMove = pfnRunPlayerMove;
	meta_engfuncs.pfnNumberOfEntities = pfnNumberOfEntities;
	meta_engfuncs.pfnGetInfoKeyBuffer = pfnGetInfoKeyBuffer;
	meta_engfuncs.pfnInfoKeyValue = pfnInfoKeyValue;
	meta_engfuncs.pfnSetKeyValue = pfnSetKeyValue;
	meta_engfuncs.pfnSetClientKeyValue = pfnSetClientKeyValue;
	meta_engfuncs.pfnIsMapValid = pfnIsMapValid;
	meta_engfuncs.pfnStaticDecal = pfnStaticDecal;
	meta_engfuncs.pfnPrecacheGeneric = pfnPrecacheGeneric;
	meta_engfuncs.pfnGetPlayerUserId = pfnGetPlayerUserId;
	meta_engfuncs.pfnBuildSoundMsg = pfnBuildSoundMsg;
	meta_engfuncs.pfnIsDedicatedServer = pfnIsDedicatedServer;
	meta_engfuncs.pfnCVarGetPointer = pfnCVarGetPointer;
	meta_engfuncs.pfnGetPlayerWONId = pfnGetPlayerWONId;

	gBotGlobals.Init();
	gBotGlobals.GetModInfo();

	SetupMenus();


	std::memcpy(pengfuncsFromEngine, &meta_engfuncs, sizeof(enginefuncs_t));

	return 1;
}

void WINAPI GiveFnptrsToDll(const enginefuncs_t* pengfuncsFromEngine, globalvars_t* pGlobals)
{
	std::memcpy(&g_engfuncs, pengfuncsFromEngine, sizeof(enginefuncs_t));
	gpGlobals = pGlobals;

	g_argv = static_cast<char*>(std::malloc(1024));
}

#endif