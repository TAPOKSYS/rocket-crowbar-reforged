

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

#ifndef METAMOD_H
#define METAMOD_H

#include "meta_api.h"
#include "mlist.h"
#include "mreg.h"
#include "conf_meta.h"
#include "osdep.h"
#include "progdefs.h"
#include "types_meta.h"

#define PLUGINS_INI			"addons/metamod/plugins.ini"
#define OLD_PLUGINS_INI		"metamod.ini"

#define EXEC_CFG			"addons/metamod/exec.cfg"
#define OLD_EXEC_CFG		"metaexec.cfg"

#define OLD_GAMEDLL_TXT		"metagame.ini"

#define CONFIG_INI			"addons/metamod/config.ini"

extern cvar_t meta_version;

typedef struct gamedll_s {
	char name[NAME_MAX];
	char *desc;
	char gamedir[PATH_MAX];
	char pathname[PATH_MAX];
	char const *file;
	char real_pathname[PATH_MAX];
	DLHANDLE handle;
	gamedll_funcs_t funcs;
} gamedll_t;
extern gamedll_t GameDLL;

extern enginefuncs_t g_engfuncs;
extern globalvars_t  *gpGlobals;

extern enginefuncs_t g_plugin_engfuncs;

typedef struct engine_s {
	enginefuncs_t	*funcs;
	globalvars_t	*globals;
	enginefuncs_t	*pl_funcs;
} engine_t;
extern engine_t Engine;

extern MConfig *Config;

extern MPluginList *Plugins;

extern MRegCmdList *RegCmds;

extern MRegCvarList *RegCvars;

extern MRegMsgList *RegMsgs;

#ifdef UNFINISHED
extern MHookList *Hooks;
#endif

extern meta_globals_t PublicMetaGlobals;
extern meta_globals_t PrivateMetaGlobals;

void metamod_startup();

mBOOL meta_init_gamedll();
mBOOL meta_load_gamedll();




#define SETUP_API_CALLS_void(FN_TYPE, pfnName, api_info_table) \
	int i; \
	META_RES mres=MRES_UNSET, status=MRES_UNSET, prev_mres=MRES_UNSET; \
	MPlugin *iplug; \
	FN_TYPE pfn_routine=NULL; \
	int loglevel=(api_info_table).pfnName.loglevel; \
	char *pfn_string=(api_info_table).pfnName.name; \
	memset(&PublicMetaGlobals, 0, sizeof(PublicMetaGlobals));

#define CALL_PLUGIN_API_void(post, pfnName, pfn_args, api_table) \
	prev_mres=MRES_UNSET; \
	for(i=0; i < Plugins->endlist; i++) { \
		iplug=&Plugins->plist[i]; \
		if (iplug->status != PL_RUNNING) \
			continue; \
		if(iplug->api_table && (pfn_routine=iplug->api_table->pfnName)); \
		else \
			  \
			continue; \
		 \
		PublicMetaGlobals.mres = MRES_UNSET; \
		PublicMetaGlobals.prev_mres = prev_mres; \
		PublicMetaGlobals.status = status; \
		 \
		META_DEBUG(loglevel, ("Calling %s:%s%s()", iplug->file, pfn_string, ((post)?"_Post":""))); \
		pfn_routine pfn_args; \
		 \
		mres=PublicMetaGlobals.mres; \
		if(mres > status) \
			status = mres; \
		 \
		prev_mres = mres; \
		if(mres==MRES_UNSET) \
			META_ERROR("Plugin didn't set meta_result: %s:%s%s()", iplug->file, pfn_string, ((post)?"_Post":"")); \
		if((post) && mres==MRES_SUPERCEDE) \
			META_ERROR("MRES_SUPERCEDE not valid in Post functions: %s:%s%s()", iplug->file, pfn_string, ((post)?"_Post":"")); \
	}

#define CALL_GAME_API_void(pfnName, pfn_args, api_table) \
	if(status==MRES_SUPERCEDE) { \
		META_DEBUG(loglevel, ("Skipped (supercede) %s:%s()", GameDLL.file, pfn_string)); \

 \
	} \
	else if(GameDLL.funcs.api_table) { \
		pfn_routine=NULL; \
		if(GameDLL.funcs.api_table && (pfn_routine=GameDLL.funcs.api_table->pfnName)); \
		if(pfn_routine) { \
			META_DEBUG(loglevel, ("Calling %s:%s()", GameDLL.file, pfn_string)); \
			pfn_routine pfn_args; \
		} \
		 \
		else if((void*) GameDLL.funcs.api_table != (void*) GameDLL.funcs.newapi_table) { \
			META_ERROR("Couldn't find api call: %s:%s", GameDLL.file, pfn_string); \
			status=MRES_UNSET; \
		} \
	} \
	else { \
		META_DEBUG(loglevel, ("No api table defined for api call: %s:%s", GameDLL.file, pfn_string)); \
	}

#define CALL_ENGINE_API_void(pfnName, pfn_args) \
	if(status==MRES_SUPERCEDE) { \
		META_DEBUG(loglevel, ("Skipped (supercede) engine:%s()", pfn_string)); \

 \
	} \
	else { \
		pfn_routine=NULL; \
		pfn_routine=Engine.funcs->pfnName; \
		if(pfn_routine) { \
			META_DEBUG(loglevel, ("Calling engine:%s()", pfn_string)); \
			pfn_routine pfn_args; \
		} \
		else { \
			META_ERROR("Couldn't find api call: engine:%s", pfn_string); \
			status=MRES_UNSET; \
		} \
	}

#define RETURN_API_void() \
	return;



#define SETUP_API_CALLS(ret_t, ret_init, FN_TYPE, pfnName, api_info_table) \
	int i; \
	ret_t dllret=ret_init; \
	ret_t override_ret=ret_init; \
	ret_t pub_override_ret=ret_init; \
	ret_t orig_ret=ret_init; \
	ret_t pub_orig_ret=ret_init; \
	META_RES mres=MRES_UNSET, status=MRES_UNSET, prev_mres=MRES_UNSET; \
	MPlugin *iplug; \
	FN_TYPE pfn_routine=NULL; \
	int loglevel=(api_info_table).pfnName.loglevel; \
	char *pfn_string=(api_info_table).pfnName.name; \
	memset(&PublicMetaGlobals, 0, sizeof(PublicMetaGlobals));

#define CALL_PLUGIN_API(post, ret_init, pfnName, pfn_args, MRES_TYPE, api_table) \
	override_ret=ret_init; \
	prev_mres=MRES_UNSET; \
	for(i=0; i < Plugins->endlist; i++) { \
		if (Plugins->plist[i].status != PL_RUNNING) \
			continue; \
		iplug=&Plugins->plist[i]; \
		if(iplug->api_table && (pfn_routine=iplug->api_table->pfnName)); \
		else \
			  \
			continue; \
		 \
		PublicMetaGlobals.mres = MRES_UNSET; \
		PublicMetaGlobals.prev_mres = prev_mres; \
		PublicMetaGlobals.status = status; \
		pub_orig_ret = orig_ret; \
		PublicMetaGlobals.orig_ret = &pub_orig_ret; \
		if(status==(MRES_TYPE)) { \
			pub_override_ret = override_ret; \
			PublicMetaGlobals.override_ret = &pub_override_ret; \
		} \
		 \
		META_DEBUG(loglevel, ("Calling %s:%s%s()", iplug->file, pfn_string, ((post)?"_Post":""))); \
		dllret=pfn_routine pfn_args; \
		 \
		mres=PublicMetaGlobals.mres; \
		if(mres > status) \
			status = mres; \
		 \
		prev_mres = mres; \
		if(mres==(MRES_TYPE)) \
			override_ret = pub_override_ret = dllret; \
		else if(mres==MRES_UNSET) \
			META_ERROR("Plugin didn't set meta_result: %s:%s%s()", iplug->file, pfn_string, ((post)?"_Post":"")); \
		else if((post) && mres==MRES_SUPERCEDE) \
			META_ERROR("MRES_SUPERCEDE not valid in Post functions: %s:%s%s()", iplug->file, pfn_string, ((post)?"_Post":"")); \
	}

#define CALL_GAME_API(pfnName, pfn_args, api_table) \
	if(status==MRES_SUPERCEDE) { \
		META_DEBUG(loglevel, ("Skipped (supercede) %s:%s()", GameDLL.file, pfn_string)); \
		orig_ret = pub_orig_ret = override_ret; \
		PublicMetaGlobals.orig_ret = &pub_orig_ret; \

 \
	} \
	else if(GameDLL.funcs.api_table) { \
		pfn_routine=NULL; \
		if(GameDLL.funcs.api_table && (pfn_routine=GameDLL.funcs.api_table->pfnName)); \
		if(pfn_routine) { \
			META_DEBUG(loglevel, ("Calling %s:%s()", GameDLL.file, pfn_string)); \
			dllret=pfn_routine pfn_args; \
			orig_ret = dllret; \
		} \
		 \
		else if((void*) GameDLL.funcs.api_table != (void*) GameDLL.funcs.newapi_table) { \
			META_ERROR("Couldn't find api call: %s:%s", GameDLL.file, pfn_string); \
			status=MRES_UNSET; \
		} \
	} \
	else { \
		META_DEBUG(loglevel, ("No api table defined for api call: %s:%s", GameDLL.file, pfn_string)); \
	}

#define CALL_ENGINE_API(pfnName, pfn_args) \
	if(status==MRES_SUPERCEDE) { \
		META_DEBUG(loglevel, ("Skipped (supercede) engine:%s()", pfn_string)); \
		orig_ret = pub_orig_ret = override_ret; \
		PublicMetaGlobals.orig_ret = &pub_orig_ret; \

 \
	} \
	else { \
		pfn_routine=NULL; \
		pfn_routine=Engine.funcs->pfnName; \
		if(pfn_routine) { \
			META_DEBUG(loglevel, ("Calling engine:%s()", pfn_string)); \
			dllret=pfn_routine pfn_args; \
			orig_ret = dllret; \
		} \
		else { \
			META_ERROR("Couldn't find api call: engine:%s", pfn_string); \
			status=MRES_UNSET; \
		} \
	}

#define RETURN_API() \
	if(status==MRES_OVERRIDE) { \
		META_DEBUG(loglevel, ("Returning (override) %s()", pfn_string)); \
		return(override_ret); \
	} \
	else \
		return(orig_ret);



#endif
