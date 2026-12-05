

/*
 * Copyright (c) 2001-2003 Will Day <willday@hpgx.net>
 *
 *    This file is part of Metamod.
 *
 *    Metamod is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    Metamod is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with Metamod; if not, write to the Free Software Foundation,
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

#ifndef MPLUGIN_H
#define MPLUGIN_H

#include <time.h>

#include <eiface.h>

#include "types_meta.h"
#include "meta_api.h"
#include "api_info.h"
#include "support_meta.h"


typedef enum : std::uint8_t
{
	PL_EMPTY = 0,
	PL_VALID,
	PL_BADFILE,
	PL_OPENED,
	PL_FAILED,
	PL_RUNNING,
	PL_PAUSED,
} PLUG_STATUS;

typedef enum : std::uint8_t
{
	PA_NULL = 0,
	PA_NONE,
	PA_KEEP,
	PA_LOAD,
	PA_ATTACH,
	PA_UNLOAD,
	PA_RELOAD,
} PLUG_ACTION;

typedef enum : std::uint8_t
{
	PS_INI = 0,
	PS_CMD,
} PLOAD_SOURCE;

typedef enum : std::uint8_t
{
	SL_SIMPLE = 0,
	SL_SHOW,
	SL_ALLOWED,
	SL_NOW,
} STR_LOADTIME;

typedef enum : std::uint8_t
{
	ST_SIMPLE = 0,
	ST_SHOW,
} STR_STATUS;

typedef enum : std::uint8_t
{
	SA_SIMPLE = 0,
	SA_SHOW,
} STR_ACTION;

typedef enum : std::uint8_t
{
	SO_SIMPLE = 0,
	SO_SHOW,
} STR_SOURCE;

class MPlugin {
	private:
		mBOOL query();
		mBOOL attach(PLUG_LOADTIME now);
		mBOOL detach(PLUG_LOADTIME now, PL_UNLOAD_REASON reason);
		gamedll_funcs_t gamedll_funcs;
		mutil_funcs_t mutil_funcs;
	public:
		int index;
		char filename[PATH_MAX];
		char *file;
		char desc[MAX_DESC_LEN];
		char pathname[PATH_MAX];
		PLUG_STATUS status;
		PLUG_ACTION action;
		PLOAD_SOURCE source;

		DLHANDLE handle;
		plugin_info_t *info;
		time_t time_loaded;

		DLL_FUNCTIONS *dllapi_table;
		DLL_FUNCTIONS *dllapi_post_table;
		NEW_DLL_FUNCTIONS *newapi_table;
		NEW_DLL_FUNCTIONS *newapi_post_table;
		enginefuncs_t *engine_table;
		enginefuncs_t *engine_post_table;

		mBOOL ini_parseline(char *line);
		mBOOL cmd_parseline(const char *line);
		mBOOL check_input();

		mBOOL resolve();
		char *resolve_dirs(char *path);
		char *resolve_prefix(char *path);
		char *resolve_suffix(char *path);

		mBOOL load(PLUG_LOADTIME now);
		mBOOL unload(PLUG_LOADTIME now, PL_UNLOAD_REASON reason);
		mBOOL reload(PLUG_LOADTIME now, PL_UNLOAD_REASON reason);
		mBOOL pause();
		mBOOL unpause();
		mBOOL retry(PLUG_LOADTIME now, PL_UNLOAD_REASON reason);
		mBOOL clear();
		void show();

		mBOOL newer_file();

		char *str_status(STR_STATUS fmt);
		char *str_action(STR_ACTION fmt);
		char *str_source(STR_SOURCE fmt);

		char *str_reason(PL_UNLOAD_REASON preason);
		char *str_loadtime(PLUG_LOADTIME pallow, STR_LOADTIME fmt);

		char *str_status()		{ return(str_status(ST_SIMPLE)); }
		char *str_action()		{ return(str_action(SA_SIMPLE)); }
		char *str_source()		{ return(str_source(SO_SIMPLE)); }

		char *str_loadable() { 
			if(info) return(str_loadtime(info->loadable, SL_SIMPLE)); 
			else return(" -");
		}

		char *str_unloadable() { 
			if(info) return(str_loadtime(info->unloadable, SL_SIMPLE)); 
			else return(" -");
		}

		char *str_loadable(STR_LOADTIME fmt) { 
			if(info) return(str_loadtime(info->loadable, fmt)); 
			else return(" -");
		}

		char *str_unloadable(STR_LOADTIME fmt) { 
			if(info) return(str_loadtime(info->unloadable, fmt)); 
			else return(" -");
		}
};

#define SHOW_IFDEF(api_table, info_table, pfnName, pre_str, post_str) \
	if((api_table)->pfnName) { META_CONS("%s%s%s", pre_str, (info_table).pfnName.name, post_str); n++;}

#define SHOW_DEF_DLLAPI(api_table, pre_str, post_str) \
	n=0; \
	SHOW_IFDEF(api_table, dllapi_info, pfnGameInit, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSpawn, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnThink, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnUse, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnTouch, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnBlocked, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnKeyValue, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSave, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnRestore, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSetAbsBox, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSaveWriteFields, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSaveReadFields, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSaveGlobalState, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnRestoreGlobalState, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnResetGlobalState, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnClientConnect, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnClientDisconnect, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnClientKill, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnClientPutInServer, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnClientCommand, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnClientUserInfoChanged,	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnServerActivate, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnServerDeactivate, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnPlayerPreThink, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnPlayerPostThink, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnStartFrame, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnParmsNewLevel, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnParmsChangeLevel, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnGetGameDescription, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnPlayerCustomization, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSpectatorConnect, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSpectatorDisconnect, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSpectatorThink, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSys_Error, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnPM_Move, 				pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnPM_Init, 				pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnPM_FindTextureType, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnSetupVisibility, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnUpdateClientData, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnAddToFullPack, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnCreateBaseline, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnRegisterEncoders, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnGetWeaponData, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnCmdStart, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnCmdEnd, 				pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnConnectionlessPacket, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnGetHullBounds, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnCreateInstancedBaselines, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnInconsistentFile, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, dllapi_info, pfnAllowLagCompensation, 		pre_str, post_str);

#define SHOW_DEF_NEWAPI(api_table, pre_str, post_str) \
	n=0; \
	SHOW_IFDEF(api_table, newapi_info, pfnOnFreeEntPrivateData,	pre_str, post_str); \
	SHOW_IFDEF(api_table, newapi_info, pfnGameShutdown,		pre_str, post_str); \
	SHOW_IFDEF(api_table, newapi_info, pfnShouldCollide,	pre_str, post_str)

#define SHOW_DEF_ENGINE(api_table, pre_str, post_str) \
	n=0; \
	SHOW_IFDEF(api_table, engine_info, pfnPrecacheModel, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPrecacheSound, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetModel, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnModelIndex, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnModelFrames, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetSize, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnChangeLevel, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetSpawnParms, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSaveSpawnParms, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnVecToYaw, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnVecToAngles, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnMoveToOrigin, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnChangeYaw, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnChangePitch, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFindEntityByString, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetEntityIllum, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFindEntityInSphere, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFindClientInPVS, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnEntitiesInPVS, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnMakeVectors, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnAngleVectors, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCreateEntity, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnRemoveEntity, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCreateNamedEntity, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnMakeStatic, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnEntIsOnFloor, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDropToFloor, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWalkMove, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetOrigin, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnEmitSound, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnEmitAmbientSound, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTraceLine, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTraceToss, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTraceMonsterHull, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTraceHull, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTraceModel, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTraceTexture, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTraceSphere, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetAimVector, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnServerCommand, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnServerExecute, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnClientCommand, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnParticleEffect, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnLightStyle, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDecalIndex, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPointContents, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnMessageBegin, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnMessageEnd, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteByte, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteChar, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteShort, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteLong, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteAngle, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteCoord, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteString, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnWriteEntity, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCVarRegister, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCVarGetFloat, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCVarGetString, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCVarSetFloat, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCVarSetString, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnAlertMessage, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnEngineFprintf, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPvAllocEntPrivateData, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPvEntPrivateData, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFreeEntPrivateData, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSzFromIndex, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnAllocString, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetVarsOfEnt, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPEntityOfEntOffset, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnEntOffsetOfPEntity, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnIndexOfEdict, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPEntityOfEntIndex, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFindEntityByVars, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetModelPtr, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnRegUserMsg, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnAnimationAutomove, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetBonePosition, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFunctionFromName, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnNameForFunction, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnClientPrintf, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnServerPrint, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCmd_Args, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCmd_Argv, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCmd_Argc, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetAttachment, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCRC32_Init, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCRC32_ProcessBuffer, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCRC32_ProcessByte, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCRC32_Final, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnRandomLong, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnRandomFloat, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetView, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnTime, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCrosshairAngle, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnLoadFileForMe, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFreeFile, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnEndSection, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCompareFileTime, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetGameDir, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCvar_RegisterVariable, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnFadeClientVolume, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetClientMaxspeed, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCreateFakeClient, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnRunPlayerMove, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnNumberOfEntities, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetInfoKeyBuffer, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnInfoKeyValue, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetKeyValue, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetClientKeyValue, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnIsMapValid, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnStaticDecal, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPrecacheGeneric, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetPlayerUserId, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnBuildSoundMsg, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnIsDedicatedServer, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCVarGetPointer, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetPlayerWONId, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnInfo_RemoveKey, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetPhysicsKeyValue, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetPhysicsKeyValue, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetPhysicsInfoString,		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPrecacheEvent, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnPlaybackEvent, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetFatPVS, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetFatPAS, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCheckVisibility, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDeltaSetField, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDeltaUnsetField, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDeltaAddEncoder, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetCurrentPlayer, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCanSkipPlayer, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDeltaFindField, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDeltaSetFieldByIndex, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnDeltaUnsetFieldByIndex, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSetGroupMask, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCreateInstancedBaseline, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnCvar_DirectSet, 			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnForceUnmodified, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetPlayerStats, 		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnAddServerCommand, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnVoice_GetClientListening, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnVoice_SetClientListening, 	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetPlayerAuthId,			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSequenceGet,				pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnSequencePickSentence,		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetFileSize,				pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetApproxWavePlayLen,		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnIsCareerMatch,			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetLocalizedStringLength,			pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnRegisterTutorMessageShown,		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnGetTimesTutorMessageShown,		pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnProcessTutorMessageDecayBuffer,	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnConstructTutorMessageDecayBuffer,	pre_str, post_str); \
	SHOW_IFDEF(api_table, engine_info, pfnResetTutorMessageDecayData,		pre_str, post_str); \


#endif
