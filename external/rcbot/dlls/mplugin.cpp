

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

#include <errno.h>
#include <malloc.h>
#include <sys/types.h>
#include <sys/stat.h>

#include <extdll.h>

#include "mplugin.h"
#include "metamod.h"
#include "mreg.h"
#include "mhook.h"
#include "h_export.h"
#include "dllapi.h"
#include "support_meta.h"
#include "types_meta.h"
#include "log_meta.h"
#include "osdep.h"


mBOOL MPlugin::ini_parseline(char *line) {
	char *token;
	char *ptr_token;
	char *cp;

	if(line[0]=='#' || line[0]==';' || strstr(line, "//")==line) {
		META_DEBUG(7, ("ini: Ignoring commented line: %s", line));
		RETURN_ERRNO(mFALSE, ME_COMMENT);
	}

	token=strtok_r(line, " \t", &ptr_token);
	if(!token)
		RETURN_ERRNO(mFALSE, ME_FORMAT);
	if(strcasecmp(token, PLATFORM)) {
		META_DEBUG(7, ("ini: Ignoring entry for %s", token));
		RETURN_ERRNO(mFALSE, ME_OSNOTSUP);
	}

	token=strtok_r(NULL, " \t\r\n", &ptr_token);
	if(!token)
		RETURN_ERRNO(mFALSE, ME_FORMAT);
	STRNCPY(filename, token, sizeof(filename));
	normalize_pathname(filename);
	cp=strrchr(filename, '/');
	if(cp)
		file=cp+1;
	else
		file=filename;

	token=strtok_r(NULL, "\n\r", &ptr_token);
	if(token) {
		token=token+strspn(token, " \t");
		STRNCPY(desc, token, sizeof(desc));
	}
	else {
		snprintf(desc, sizeof(desc), "<%s>", file);
	}

	full_gamedir_path(filename, pathname);

	source=PS_INI;
	status=PL_VALID;
	return(mTRUE);
}

mBOOL MPlugin::cmd_parseline(const char *line) {
	char buf[NAME_MAX + PATH_MAX + MAX_DESC_LEN];
	char *token;
	char *ptr_token;
	char *cp;

	STRNCPY(buf, line, sizeof(buf));

	token=strtok_r(buf, " \t", &ptr_token);
	if(!token)
		RETURN_ERRNO(mFALSE, ME_FORMAT);

	token=strtok_r(NULL, " \t", &ptr_token);
	if(!token)
		RETURN_ERRNO(mFALSE, ME_FORMAT);
	STRNCPY(filename, token, sizeof(filename));
	normalize_pathname(filename);
	cp=strrchr(filename, '/');
	if(cp)
		file=cp+1;
	else
		file=filename;

	token=strtok_r(NULL, "", &ptr_token);
	if(token) {
		token=token+strspn(token, " \t");
		STRNCPY(desc, token, sizeof(desc));
	}
	else {
		snprintf(desc, sizeof(desc), "<%s>", file);
	}

	full_gamedir_path(filename, pathname);

	source=PS_CMD;
	status=PL_VALID;
	return(mTRUE);
}

mBOOL MPlugin::check_input(void) {
	if(status < PL_VALID) {
		META_ERROR("dll: Tried to operate on plugin[%d] with a non-valid status (%d)", index, str_status());
		RETURN_ERRNO(mFALSE, ME_ARGUMENT);
	}
	if(!file || !file[0]) {
		META_ERROR("dll: Tried to operate on plugin[%d] with an empty file", 
				index);
		RETURN_ERRNO(mFALSE, ME_ARGUMENT);
	}
	if(!filename[0]) {
		META_ERROR("dll: Tried to operate on plugin[%d] with an empty filename",
				index);
		RETURN_ERRNO(mFALSE, ME_ARGUMENT);
	}
	if(!pathname[0]) {
		META_ERROR("dll: Tried to operate on plugin[%d] with an empty pathname",
				index);
		RETURN_ERRNO(mFALSE, ME_ARGUMENT);
	}
	if(!desc[0]) {
		snprintf(desc, sizeof(desc), "<%s>", file);
	}
	return(mTRUE);
}

mBOOL MPlugin::resolve(void) {
	char *found;
	char *cp;
	int len;
	if(!check_input()) {
		return(mFALSE);
	}
	if(is_absolute_path(filename))
		found=resolve_prefix(filename);
	else
		found=resolve_dirs(filename);

	if(!found) {
		META_DEBUG(2, ("Couldn't resolve '%s' to file", filename));
		RETURN_ERRNO(mFALSE, ME_NOTFOUND);
	}
	META_DEBUG(2, ("Resolved '%s' to file '%s'", filename, found));
	STRNCPY(pathname, found, sizeof(pathname));
	cp=strrchr(pathname, '/');
	if(cp)
		file=cp+1;
	else
		file=pathname;
	len=strlen(GameDLL.gamedir);
	if(strncasecmp(pathname, GameDLL.gamedir, len) == 0)
		STRNCPY(filename, pathname+len+1, sizeof(filename));
	else
		STRNCPY(filename, pathname, sizeof(filename));

	return(mTRUE);
}

char *MPlugin::resolve_dirs(char *path) {
	struct stat st;
	static char buf[PATH_MAX];
	char *found;

	snprintf(buf, sizeof(buf), "%s/%s", GameDLL.gamedir, path);
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);
	if((found=resolve_prefix(buf)))
		return(found);

	snprintf(buf, sizeof(buf), "%s/dlls/%s", GameDLL.gamedir, path);
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);
	if((found=resolve_prefix(buf)))
		return(found);

	return(NULL);
}

char *MPlugin::resolve_prefix(char *path) {
	struct stat st;
	char *cp, *fname;
	char dname[PATH_MAX];
	static char buf[PATH_MAX];
	char *found;

	STRNCPY(dname, path, sizeof(dname));
	cp=strrchr(dname, '/');
	if(cp) {
		*cp='\0';
		fname=cp+1;
		snprintf(buf, sizeof(buf), "%s/mm_%s", dname, fname);
	}
	else {
		snprintf(buf, sizeof(buf), "mm_%s", path);
	}
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);
	if((found=resolve_suffix(buf)))
		return(found);

	if((found=resolve_suffix(path)))
		return(found);

	return(NULL);
}

char *MPlugin::resolve_suffix(char *path) {
	struct stat st;
	static char buf[PATH_MAX];
	char *found;

	if(!strstr(path, "_mm")) {
		char *tmpbuf;
		snprintf(buf, sizeof(buf), "%s_mm", path);
		tmpbuf=strdup(buf);
		found=resolve_suffix(tmpbuf);
		free(tmpbuf);
		if(found) return(found);
	}
	if(!strstr(path, "_MM")) {
		char *tmpbuf;
		snprintf(buf, sizeof(buf), "%s_MM", path);
		tmpbuf=strdup(buf);
		found=resolve_suffix(tmpbuf);
		free(tmpbuf);
		if(found) return(found);
	}

#ifdef _WIN32
	snprintf(buf, sizeof(buf), "%s.dll", path);
#elif defined(linux)
	snprintf(buf, sizeof(buf), "%s.so", path);
#else
#error "OS unrecognized"
#endif
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);

#ifdef linux
	snprintf(buf, sizeof(buf), "%s_i386.so", path);
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);
	snprintf(buf, sizeof(buf), "%s_i486.so", path);
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);
	snprintf(buf, sizeof(buf), "%s_i586.so", path);
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);
	snprintf(buf, sizeof(buf), "%s_i686.so", path);
	if(stat(buf, &st) == 0 && S_ISREG(st.st_mode))
		return(buf);
#endif

	return(NULL);
}

mBOOL MPlugin::load(PLUG_LOADTIME now) {
	if(!check_input()) {
		RETURN_ERRNO(mFALSE, ME_ARGUMENT);
	}
	if(status >= PL_RUNNING) {
		META_ERROR("dll: Not loading plugin '%s'; already loaded (status=%s)", 
				desc, str_status());
		RETURN_ERRNO(mFALSE, ME_ALREADY);
	}
	if(action != PA_LOAD && action != PA_ATTACH) {
		META_ERROR("dll: Not loading plugin '%s'; not marked for load (action=%s)", desc, str_action());
		RETURN_ERRNO(mFALSE, ME_BADREQ);
	}

	if(status != PL_OPENED) {
		if(!query()) {
			META_ERROR("dll: Skipping plugin '%s'; couldn't query", desc);
			if(meta_errno != ME_DLOPEN) {
				if(DLCLOSE(handle) != 0) {
					META_ERROR("dll: Couldn't close plugin file '%s': %s", 
							file, DLERROR());
				}
				else
					handle=NULL;
			}
			status=PL_BADFILE;
			return(mFALSE);
		}
		status=PL_OPENED;
	}

	if(info->loadable < now) {
		if(info->loadable > PT_STARTUP) {
			META_DEBUG(2, ("dll: Delaying load plugin '%s'; can't attach now: allowed=%s; now=%s", 
						desc, str_loadable(), str_loadtime(now, SL_SIMPLE)));
			RETURN_ERRNO(mFALSE, ME_DELAYED);
		}
		else {
			META_DEBUG(2, ("dll: Failed load plugin '%s'; can't attach now: allowed=%s; now=%s", 
						desc, str_loadable(), str_loadtime(now, SL_SIMPLE)));
			action=PA_NONE;
			RETURN_ERRNO(mFALSE, ME_NOTALLOWED);
		}
	}

	if(attach(now) != mTRUE) {
		META_ERROR("dll: Failed to attach plugin '%s'", desc);
		status=PL_FAILED;
		return(mFALSE);
	}
	status=PL_RUNNING;
	action=PA_NONE;

	if(now != PT_STARTUP) {
		FN_GAMEINIT pfn_gameinit=NULL;
		if(dllapi_table && (pfn_gameinit=dllapi_table->pfnGameInit))
			pfn_gameinit();
	}

	META_LOG("dll: Loaded plugin '%s': %s v%s %s, %s", desc, info->name, 
			info->version, info->date, info->author);
	return(mTRUE);
}

mBOOL MPlugin::query(void) {
	META_INIT_FN pfn_init;
	GIVE_ENGINE_FUNCTIONS_FN pfn_give_engfuncs;
	META_QUERY_FN pfn_query;

	if(!(handle=DLOPEN(pathname))) {
		META_ERROR("dll: Failed query plugin '%s'; Couldn't open file '%s': %s",
				desc, pathname, DLERROR());
		RETURN_ERRNO(mFALSE, ME_DLOPEN);
	}

	pfn_query = (META_QUERY_FN) DLSYM(handle, "Meta_Query");
	if(!pfn_query) {
		META_ERROR("dll: Failed query plugin '%s'; Couldn't find Meta_Query(): %s", desc, DLERROR());
		RETURN_ERRNO(mFALSE, ME_DLMISSING);
	}

	pfn_init = (META_INIT_FN) DLSYM(handle, "Meta_Init");
	if(pfn_init) {
		pfn_init();
		META_DEBUG(6, ("dll: Plugin '%s': Called Meta_Init()", desc));
	}
	else {
		META_DEBUG(5, ("dll: no Meta_Init present in plugin '%s'", desc));
	}
	
	if(!(pfn_give_engfuncs = (GIVE_ENGINE_FUNCTIONS_FN) DLSYM(handle, "GiveFnptrsToDll"))) {
		META_ERROR("dll: Failed query plugin '%s'; Couldn't find GiveFnptrsToDll(): %s", desc, DLERROR());
		RETURN_ERRNO(mFALSE, ME_DLMISSING);
	}
	pfn_give_engfuncs(Engine.pl_funcs, Engine.globals);
	META_DEBUG(6, ("dll: Plugin '%s': Called GiveFnptrsToDll()", desc));

	meta_errno=ME_NOERROR;
	info=NULL;
	memcpy(&mutil_funcs, &MetaUtilFunctions, sizeof(mutil_funcs));

	if(pfn_query(META_INTERFACE_VERSION, &info, &mutil_funcs) != TRUE) {
		META_ERROR("dll: Failed query plugin '%s'; Meta_Query returned error", 
				desc);
		meta_errno=ME_DLERROR;
	}
	else {
		META_DEBUG(6, ("dll: Plugin '%s': Called Meta_Query() successfully", 
					desc));
	}

	if(info && !FStrEq(info->ifvers, META_INTERFACE_VERSION)) {
		int mmajor=0, mminor=0, pmajor=0, pminor=0;
		META_DEBUG(3, ("dll: Note: Plugin '%s' interface version didn't match; expected %s, found %s", desc, META_INTERFACE_VERSION, info->ifvers));
		sscanf(META_INTERFACE_VERSION, "%d:%d", &mmajor, &mminor);
		sscanf(info->ifvers, "%d:%d", &pmajor, &pminor);
		if(pmajor > mmajor || (pmajor==mmajor && pminor > mminor)) {
			META_ERROR("dll: Plugin '%s' requires a newer version of Metamod (Metamod needs at least interface %s not the current %s)", desc, info->ifvers, META_INTERFACE_VERSION);
			meta_errno=ME_IFVERSION;
		}
		else if(pmajor < mmajor) {
			META_ERROR("dll: Plugin '%s' is out of date and incompatible with this version of Metamod; please find a newer version of the plugin (plugin needs at least interface %s not the current %s)", desc, META_INTERFACE_VERSION, info->ifvers);
			meta_errno=ME_IFVERSION;
		}
		else if(pmajor==mmajor && pminor < mminor)
			META_LOG("dll: Note: plugin '%s' is using an older interface version (%s), not the latest interface version (%s); there might be an updated version of the plugin", desc, info->ifvers, META_INTERFACE_VERSION);
		else
			META_LOG("dll: Plugin '%s': unexpected version comparision; metavers=%s, mmajor=%d, mminor=%d; plugvers=%s, pmajor=%d, pminor=%d", 
					desc, META_INTERFACE_VERSION, mmajor, mminor, info->ifvers, pmajor, pminor);
	}

	if(meta_errno == ME_IFVERSION) {
		META_ERROR("dll: Rejected plugin '%s' due to interface version incompatibility (mm=%s, pl=%s)", desc, META_INTERFACE_VERSION, info->ifvers);
		return(mFALSE);
	}
	else if(meta_errno != ME_NOERROR)
		return(mFALSE);

	if(!info) {
		META_ERROR("dll: Failed query plugin '%s'; Empty info structure", desc);
		RETURN_ERRNO(mFALSE, ME_NULLRESULT);
	}
	if(desc[0] == '<')
		STRNCPY(desc, info->name, sizeof(desc));
	META_DEBUG(6, ("dll: Plugin '%s': Query successful", desc));
	return(mTRUE);
}

mBOOL MPlugin::attach(PLUG_LOADTIME now) {
	int ret;
	int iface_vers;

	META_ATTACH_FN pfn_attach;
	META_FUNCTIONS meta_table;

	if(GameDLL.funcs.dllapi_table && !gamedll_funcs.dllapi_table) {
		gamedll_funcs.dllapi_table = (DLL_FUNCTIONS *) malloc(sizeof(DLL_FUNCTIONS));
		if(!gamedll_funcs.dllapi_table) {
			META_ERROR("dll: Failed attach plugin '%s': Failed malloc() for dllapi_table");
			RETURN_ERRNO(mFALSE, ME_NOMEM);
		}
		memcpy(gamedll_funcs.dllapi_table, GameDLL.funcs.dllapi_table, 
				sizeof(DLL_FUNCTIONS));
	}
	if(GameDLL.funcs.newapi_table && !gamedll_funcs.newapi_table) {
		gamedll_funcs.newapi_table = (NEW_DLL_FUNCTIONS *) malloc(sizeof(NEW_DLL_FUNCTIONS));
		if(!gamedll_funcs.newapi_table) {
			META_ERROR("dll: Failed attach plugin '%s': Failed malloc() for newapi_table");
			RETURN_ERRNO(mFALSE, ME_NOMEM);
		}
		memcpy(gamedll_funcs.newapi_table, GameDLL.funcs.newapi_table, 
				sizeof(NEW_DLL_FUNCTIONS));
	}
	if(!(pfn_attach = (META_ATTACH_FN) DLSYM(handle, "Meta_Attach"))) {
		META_ERROR("dll: Failed attach plugin '%s': Couldn't find Meta_Attach(): %s", desc, DLERROR());
		RETURN_ERRNO(mFALSE, ME_DLMISSING);
	}

	memset(&meta_table, 0, sizeof(meta_table));
	ret=pfn_attach(now, &meta_table, &PublicMetaGlobals, &gamedll_funcs);
	if(ret != TRUE) {
		META_ERROR("dll: Failed attach plugin '%s': Error from Meta_Attach(): %d", desc, ret);
		RETURN_ERRNO(mFALSE, ME_DLERROR);
	}
	META_DEBUG(6, ("dll: Plugin '%s': Called Meta_Attach() successfully", desc));

#define GET_FUNC_TABLE_FROM_PLUGIN(pfnGetFuncs, STR_GetFuncs, struct_field, API_TYPE, TABLE_TYPE, vers_pass, vers_int, vers_want) \
	if(meta_table.pfnGetFuncs) { \
		struct_field = (TABLE_TYPE*) malloc(sizeof(TABLE_TYPE)); \
		if(meta_table.pfnGetFuncs(struct_field, vers_pass)) { \
			META_DEBUG(3, ("dll: Plugin '%s': Found %s", desc, STR_GetFuncs)); \
		} \
		else { \
			META_ERROR("dll: Failure calling %s in plugin '%s'", STR_GetFuncs, desc); \
			if(vers_int != vers_want) \
				META_ERROR("dll: Interface version didn't match; expected %d, found %d", vers_want, vers_int); \
		} \
	} \
	else { \
		META_DEBUG(5, ("dll: Plugin '%s': No %s", desc, STR_GetFuncs)); \
		struct_field=NULL; \
	}

	if(GameDLL.funcs.newapi_table) {
		iface_vers=NEW_DLL_FUNCTIONS_VERSION;
		GET_FUNC_TABLE_FROM_PLUGIN(pfnGetNewDLLFunctions, 
				"GetNewDLLFunctions", newapi_table, 
				NEW_DLL_FUNCTIONS_FN, NEW_DLL_FUNCTIONS,
				&iface_vers, iface_vers, NEW_DLL_FUNCTIONS_VERSION);
		iface_vers=NEW_DLL_FUNCTIONS_VERSION;
		GET_FUNC_TABLE_FROM_PLUGIN(pfnGetNewDLLFunctions_Post, 
				"GetNewDLLFunctions_Post", newapi_post_table, 
				NEW_DLL_FUNCTIONS_FN, NEW_DLL_FUNCTIONS,
				&iface_vers, iface_vers, NEW_DLL_FUNCTIONS_VERSION);
	}

	iface_vers=INTERFACE_VERSION;
	GET_FUNC_TABLE_FROM_PLUGIN(pfnGetEntityAPI2, 
			"GetEntityAPI2", dllapi_table, 
			APIFUNCTION2, DLL_FUNCTIONS,
			&iface_vers, iface_vers, INTERFACE_VERSION);
	iface_vers=INTERFACE_VERSION;
	GET_FUNC_TABLE_FROM_PLUGIN(pfnGetEntityAPI2_Post, 
			"GetEntityAPI2_Post", dllapi_post_table, 
			APIFUNCTION2, DLL_FUNCTIONS,
			&iface_vers, iface_vers, INTERFACE_VERSION);

	if(!dllapi_table && !dllapi_post_table) {
		GET_FUNC_TABLE_FROM_PLUGIN(pfnGetEntityAPI, 
				"GetEntityAPI", dllapi_table, 
				APIFUNCTION, DLL_FUNCTIONS,
				INTERFACE_VERSION, INTERFACE_VERSION, INTERFACE_VERSION);
		GET_FUNC_TABLE_FROM_PLUGIN(pfnGetEntityAPI_Post, 
				"GetEntityAPI_Post", dllapi_post_table, 
				APIFUNCTION, DLL_FUNCTIONS,
				INTERFACE_VERSION, INTERFACE_VERSION, INTERFACE_VERSION);
	}

	iface_vers=ENGINE_INTERFACE_VERSION;
	GET_FUNC_TABLE_FROM_PLUGIN(pfnGetEngineFunctions, 
			"GetEngineFunctions", engine_table, 
			GET_ENGINE_FUNCTIONS_FN, enginefuncs_t,
			&iface_vers, iface_vers, ENGINE_INTERFACE_VERSION);
	iface_vers=ENGINE_INTERFACE_VERSION;
	GET_FUNC_TABLE_FROM_PLUGIN(pfnGetEngineFunctions_Post, 
			"GetEngineFunctions_Post", engine_post_table, 
			GET_ENGINE_FUNCTIONS_FN, enginefuncs_t,
			&iface_vers, iface_vers, ENGINE_INTERFACE_VERSION);

	if(!dllapi_table && !dllapi_post_table 
		&& !newapi_table && !newapi_post_table
		&& !engine_table && !engine_post_table)
	{
		META_LOG("dll: Plugin '%s' isn't catching _any_ functions ??", desc);
	}

	time_loaded=time(NULL);
	return(mTRUE);
}

mBOOL MPlugin::unload(PLUG_LOADTIME now, PL_UNLOAD_REASON reason) {
	if(!check_input()) {
		RETURN_ERRNO(mFALSE, ME_ARGUMENT);
	}
	if(status < PL_RUNNING) {
		META_ERROR("dll: Not unloading plugin '%s'; already unloaded (status=%s)", desc, str_status());
		RETURN_ERRNO(mFALSE, ME_ALREADY);
	}
	if(action != PA_UNLOAD && action != PA_RELOAD) {
		META_ERROR("dll: Not unloading plugin '%s'; not marked for unload (action=%s)", desc, str_action());
		RETURN_ERRNO(mFALSE, ME_BADREQ);
	}

	if(info->unloadable < now) {
		if(reason == PNL_CMD_FORCED) {
			META_DEBUG(2, ("dll: Forced unload plugin '%s' overriding allowed times: allowed=%s; now=%s", desc, str_unloadable(), str_loadtime(now, SL_SIMPLE)));
		}
		else {
			if(info->unloadable > PT_STARTUP) {
				META_DEBUG(2, ("dll: Delaying unload plugin '%s'; can't detach now: allowed=%s; now=%s", desc, str_unloadable(), str_loadtime(now, SL_SIMPLE)));
				RETURN_ERRNO(mFALSE, ME_DELAYED);
			}
			else {
				META_DEBUG(2, ("dll: Failed unload plugin '%s'; can't detach now: allowed=%s; now=%s", desc, str_unloadable(), str_loadtime(now, SL_SIMPLE)));
				action=PA_NONE;
				RETURN_ERRNO(mFALSE, ME_NOTALLOWED);
			}
		}
	}


	if(!detach(now, reason)) {
		if(reason == PNL_CMD_FORCED) {
			META_DEBUG(2, ("dll: Forced unload plugin '%s' overriding failed detach"));
		}
		else {
			META_ERROR("dll: Failed to detach plugin '%s'; ", desc);
			return(mFALSE);
		}
	}


	RegCmds->disable(index);
	RegCvars->disable(index);

#ifdef UNFINISHED
	Hooks->remove_all(info);
#endif

	if(DLCLOSE(handle) != 0) {
		META_ERROR("dll: Couldn't close plugin file '%s': %s", file, DLERROR());
		status=PL_FAILED;
		RETURN_ERRNO(mFALSE, ME_DLERROR);
	}
	handle=NULL;

	if(action==PA_UNLOAD) {
		status=PL_EMPTY;
		clear();
	}
	else if(action==PA_RELOAD) {
		status=PL_VALID;
		action=PA_LOAD;
	}
	META_LOG("dll: Unloaded plugin '%s' for reason '%s'", desc, str_reason(reason));
	return(mTRUE);
}

mBOOL MPlugin::detach(PLUG_LOADTIME now, PL_UNLOAD_REASON reason) {
	int ret;
	META_DETACH_FN pfn_detach;

	if(!(pfn_detach = (META_DETACH_FN) DLSYM(handle, "Meta_Detach"))) {
		META_ERROR("dll: Error detach plugin '%s': Couldn't find Meta_detach(): %s", desc, DLERROR());
		RETURN_ERRNO(mFALSE, ME_DLMISSING);
	}

	ret=pfn_detach(now, reason);
	if(ret != TRUE) {
		META_ERROR("dll: Failed detach plugin '%s': Error from Meta_Detach(): %d", desc, ret);
		RETURN_ERRNO(mFALSE, ME_DLERROR);
	}
	META_DEBUG(6, ("dll: Plugin '%s': Called Meta_Detach() successfully", desc));
	return(mTRUE);
}

mBOOL MPlugin::reload(PLUG_LOADTIME now, PL_UNLOAD_REASON reason) {
	if(!unload(now, reason)) {
		META_ERROR("dll: Failed to unload plugin '%s' for reloading", desc);
		return(mFALSE);
	}
	if(!load(now)) {
		META_ERROR("dll: Failed to reload plugin '%s' after unloading", desc);
		return(mFALSE);
	}
	return(mTRUE);
}

mBOOL MPlugin::pause(void) {
	if(status == PL_PAUSED) {
		META_ERROR("Not pausing plugin '%s'; already paused", desc);
		RETURN_ERRNO(mFALSE, ME_ALREADY);
	}
	if(status != PL_RUNNING) {
		META_ERROR("Cannot pause plugin '%s'; not currently running (status=%s)", desc, str_status());
		RETURN_ERRNO(mFALSE, ME_BADREQ);
	}

	if(info->unloadable < PT_ANYPAUSE) {
		META_ERROR("Cannot pause plugin '%s'; not allowed by plugin (allowed=%s)", desc, str_unloadable());
		action=PA_NONE;
		RETURN_ERRNO(mFALSE, ME_NOTALLOWED);
	}

	status=PL_PAUSED;
	META_LOG("Paused plugin '%s'", desc);
	return(mTRUE);
}

mBOOL MPlugin::unpause(void) {
	if(status != PL_PAUSED) {
		META_ERROR("Cannot unpause plugin '%s'; not currently paused (status=%s)", desc, str_status());
		RETURN_ERRNO(mFALSE, ME_BADREQ);
	}
	status=PL_RUNNING;
	META_LOG("Unpaused plugin '%s'", desc);
	return(mTRUE);
}

mBOOL MPlugin::retry(PLUG_LOADTIME now, PL_UNLOAD_REASON reason) {
	if(action==PA_LOAD)
		return(load(now));
	else if(action==PA_ATTACH)
		return(load(now));
	else if(action==PA_UNLOAD)
		return(unload(now, reason));
	else if(action==PA_RELOAD)
		return(reload(now, reason));
	else {
		META_ERROR("No pending action to retry for plugin '%s'; (status=%s, action=%s)", desc, str_status(), str_action());
		RETURN_ERRNO(mFALSE, ME_BADREQ);
	}
}

mBOOL MPlugin::clear(void) {
	if(status != PL_FAILED && status != PL_BADFILE
			&& status != PL_EMPTY && status != PL_OPENED) {
		META_ERROR("Cannot clear plugin '%s'; not marked as failed, empty, or open (status=%s)", desc, str_status());
		RETURN_ERRNO(mFALSE, ME_BADREQ);
	}
	if(handle && DLCLOSE(handle) != 0) {
		META_ERROR("dll: Couldn't close plugin file '%s': %s", file, DLERROR());
		status=PL_FAILED;
		RETURN_ERRNO(mFALSE, ME_DLERROR);
	}
	handle=NULL;

	if(gamedll_funcs.dllapi_table) free(gamedll_funcs.dllapi_table);
	if(gamedll_funcs.newapi_table) free(gamedll_funcs.newapi_table);

	status=PL_EMPTY;
	action=PA_NULL;
	handle=NULL;
	info=NULL;
	time_loaded=0;
	dllapi_table=NULL;
	dllapi_post_table=NULL;
	newapi_table=NULL;
	newapi_post_table=NULL;
	engine_table=NULL;
	engine_post_table=NULL;
	return(mTRUE);
}

void MPlugin::show(void) {
	char *cp, *tstr;
	int n, width;
	width=13;
	META_CONS("%*s: %s", width, "name", info ? info->name : "(nil)");
	META_CONS("%*s: %s", width, "desc", desc);
	META_CONS("%*s: %s", width, "status", str_status());
	META_CONS("%*s: %s", width, "action", str_action());
	META_CONS("%*s: %s", width, "filename", filename);
	META_CONS("%*s: %s", width, "file", file);
	META_CONS("%*s: %s", width, "pathname", pathname);
	META_CONS("%*s: %d", width, "index", index);
	META_CONS("%*s: %s", width, "source", str_source());
	META_CONS("%*s: %s", width, "loadable", str_loadable(SL_ALLOWED));
	META_CONS("%*s: %s", width, "unloadable", str_unloadable(SL_ALLOWED));
	META_CONS("%*s: %s", width, "version", info ? info->version : "(nil)");
	META_CONS("%*s: %s", width, "date", info ? info->date : "(nil)");
	META_CONS("%*s: %s", width, "author", info ? info->author : "(nil)");
	META_CONS("%*s: %s", width, "url", info ? info->url : "(nil)");
	META_CONS("%*s: %s", width, "logtag", info ? info->logtag : "(nil)");
	tstr=ctime(&time_loaded);
	if((cp=strchr(tstr, '\n')))
		*cp='\0';
	META_CONS("%*s: %s", width, "last loaded", tstr);

	if(dllapi_table) {
		META_CONS("DLLAPI functions:");
		SHOW_DEF_DLLAPI(dllapi_table, "   ", "");
		META_CONS("%d functions (dllapi)", n);
	}
	else
		META_CONS("No DLLAPI functions.");
	if(dllapi_post_table) {
		META_CONS("DLLAPI-Post functions:");
		SHOW_DEF_DLLAPI(dllapi_post_table, "   ", "_Post");
		META_CONS("%d functions (dllapi post)", n);
	}
	else
		META_CONS("No DLLAPI-Post functions.");

	if(newapi_table) {
		META_CONS("NEWAPI functions:");
		SHOW_DEF_NEWAPI(newapi_table, "   ", "");
		META_CONS("%d functions (newapi)", n);
	}
	else
		META_CONS("No NEWAPI functions.");
	if(newapi_post_table) {
		META_CONS("NEWAPI-Post functions:");
		SHOW_DEF_NEWAPI(newapi_post_table, "   ", "_Post");
		META_CONS("%d functions (newapi post)", n);
	}
	else
		META_CONS("No NEWAPI-Post functions.");

	if(engine_table) {
		META_CONS("Engine functions:");
		SHOW_DEF_ENGINE(engine_table, "   ", "");
		META_CONS("%d functions (engine)", n);
	}
	else
		META_CONS("No Engine functions.");
	if(engine_post_table) {
		META_CONS("Engine-Post functions:");
		SHOW_DEF_ENGINE(engine_post_table, "   ", "_Post");
		META_CONS("%d functions (engine post)", n);
	}
	else
		META_CONS("No Engine-Post functions.");
	RegCmds->show(index);
	RegCvars->show(index);
}

mBOOL MPlugin::newer_file(void) {
	struct stat st;
	time_t file_time;

	if(stat(pathname, &st) != 0)
		RETURN_ERRNO(mFALSE, ME_NOFILE);
	file_time=max(st.st_ctime, st.st_mtime);
	META_DEBUG(5, ("newer_file? file=%s; load=%d, file=%d; ctime=%d, mtime=%d",
				file, time_loaded, file_time, st.st_ctime, st.st_mtime));
	if(file_time > time_loaded)
		return(mTRUE);
	else
		RETURN_ERRNO(mFALSE, ME_NOERROR);
}

char *MPlugin::str_status(STR_STATUS fmt) {
	switch(status) {
		case PL_EMPTY:
			if(fmt==ST_SHOW) return("empt");
			else return("empty");
		case PL_VALID:
			if(fmt==ST_SHOW) return("info");
			else return("valid");
		case PL_BADFILE:
			if(fmt==ST_SHOW) return("badf");
			else return("badfile");
		case PL_OPENED:
			if(fmt==ST_SHOW) return("open");
			else return("opened");
		case PL_FAILED:
			if(fmt==ST_SHOW) return("fail");
			else return("failed");
		case PL_RUNNING:
			if(fmt==ST_SHOW) return("RUN");
			else return("running");
		case PL_PAUSED:
			if(fmt==ST_SHOW) return("PAUS");
			else return("paused");
		default:
			if(fmt==ST_SHOW) return(UTIL_VarArgs("UNK%d", status));
			return(UTIL_VarArgs("unknown (%d)", status));
	}
}

char *MPlugin::str_action(STR_ACTION fmt) {
	switch(action) {
		case PA_NULL:
			if(fmt==SA_SHOW) return("NULL");
			else return("null");
		case PA_NONE:
			if(fmt==SA_SHOW) return(" -  ");
			else return("none");
		case PA_KEEP:
			if(fmt==SA_SHOW) return("keep");
			else return("keep");
		case PA_LOAD:
			if(fmt==SA_SHOW) return("load");
			else return("load");
		case PA_ATTACH:
			if(fmt==SA_SHOW) return("atch");
			else return("attach");
		case PA_UNLOAD:
			if(fmt==SA_SHOW) return("unld");
			else return("unload");
		case PA_RELOAD:
			if(fmt==SA_SHOW) return("relo");
			else return("reload");
		default:
			if(fmt==SA_SHOW) return(UTIL_VarArgs("UNK%d", action));
			else return(UTIL_VarArgs("unknown (%d)", action));
	}
}

char *MPlugin::str_loadtime(PLUG_LOADTIME ptime, STR_LOADTIME fmt) {
	switch(ptime) {
		case PT_NEVER:
			if(fmt==SL_SHOW) return("Never");
			else return("never");
		case PT_STARTUP:
			if(fmt==SL_SHOW) return("Start");
			else if(fmt==SL_ALLOWED) return("at server startup");
			else if(fmt==SL_NOW) return("during server startup");
			else return("startup");
		case PT_CHANGELEVEL:
			if(fmt==SL_SHOW) return("Chlvl");
			else if(fmt==SL_ALLOWED) return("at changelevel");
			else if(fmt==SL_NOW) return("during changelevel");
			else return("changelevel");
		case PT_ANYTIME:
			if(fmt==SL_SHOW) return("ANY");
			else if(fmt==SL_ALLOWED) return("at any time");
			else if(fmt==SL_NOW) return("during map");
			else return("anytime");
		case PT_ANYPAUSE:
			if(fmt==SL_SHOW) return("Pause");
			else if(fmt==SL_ALLOWED) return("at any time, and pausable");
			else if(fmt==SL_NOW) return("for requested pause");
			else return("pausable");
		default:
			if(fmt==SL_SHOW) return(UTIL_VarArgs("UNK-%d", ptime));
			else return(UTIL_VarArgs("unknown (%d)", ptime));
	}
}

char *MPlugin::str_reason(PL_UNLOAD_REASON preason) {
	switch(preason) {
		case PNL_NULL:
			return("null");
		case PNL_INI_DELETED:
			return("deleted from ini file");
		case PNL_FILE_NEWER:
			return("file on disk is newer");
		case PNL_COMMAND:
			return("server command");
		case PNL_CMD_FORCED:
			return("forced by server command");
		default:
			return(UTIL_VarArgs("unknown (%d)", preason));
	}
}

char *MPlugin::str_source(STR_SOURCE fmt) {
	switch(source) {
		case PS_INI:
			if(fmt==SO_SHOW) return("ini");
			else return("ini file");
		case PS_CMD:
			if(fmt==SO_SHOW) return("cmd");
			else return("console command");
		default:
			if(fmt==SO_SHOW) return(UTIL_VarArgs("UNK%d", source));
			else return(UTIL_VarArgs("unknown (%d)", source));
	}
}
