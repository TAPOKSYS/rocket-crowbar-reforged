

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

#ifdef linux
#define _GNU_SOURCE
#endif

#include <string.h>

#include <extdll.h>
#include "sdk_util.h"

#include "reg_support.h"
#include "metamod.h"
#include "log_meta.h"



void meta_command_handler(void) {
	MRegCmd *icmd;
	const char *cmd;

	META_DEBUG(5, ("called: meta_command_handler; arg0=%s args='%s'", CMD_ARGV(0), CMD_ARGS()));
	cmd=CMD_ARGV(0);
	if(!cmd) {
		META_ERROR("Null command name in meta_command_handler() ??");
		return;
	}

	icmd=RegCmds->find(cmd);
	if(!icmd) {
		META_ERROR("Couldn't find registered plugin command: %s", cmd);
		return;
	}
	if(icmd->call() != mTRUE)
		META_CONS("[metamod: command '%s' unavailable; plugin unloaded]", cmd);
}


void meta_AddServerCommand(char *cmd_name, void (*function) (void)) {
	MPlugin *iplug=NULL; MRegCmd *icmd=NULL;

	META_DEBUG(4, ("called: meta_AddServerCommand; cmd_name=%s, function=%d", cmd_name, function));

	if(!(iplug=Plugins->find_memloc((void *)function))) {
		if(meta_errno != ME_OSNOTSUP)
			META_ERROR("Failed to find memloc for regcmd '%s'", cmd_name);
	}

	icmd=RegCmds->find(cmd_name);
	if(!icmd) {
		icmd=RegCmds->add(cmd_name);
		if(!icmd) {
			return;
		}
		REG_SVR_COMMAND(icmd->name, meta_command_handler);
	}

	icmd->pfnCmd=function;
	icmd->status=RG_VALID;
	if(iplug)
		icmd->plugid = iplug->index;
	else
		icmd->plugid = 0;
}


void meta_CVarRegister(cvar_t *pCvar) {
	MPlugin *iplug=NULL;
	MRegCvar *icvar=NULL;

	META_DEBUG(4, ("called: meta_CVarRegister; name=%s", pCvar->name));

	if(!(iplug=Plugins->find_memloc((void *)pCvar))) {
		if(meta_errno != ME_OSNOTSUP)
			META_DEBUG(1, ("Failed to find memloc for regcvar '%s'", 
						pCvar->name));
	}

	icvar=RegCvars->find(pCvar->name);
	if(!icvar) {
		icvar=RegCvars->add(pCvar->name);
		if(!icvar) {
			return;
		}
		icvar->set(pCvar);
		CVAR_REGISTER(icvar->data);
	}

	icvar->status=RG_VALID;
	if(iplug)
		icvar->plugid = iplug->index;
	else
		icvar->plugid = 0;
}



int meta_RegUserMsg(const char *pszName, int iSize) {
	char *cp;

	cp=strdup(pszName);
	return(REG_USER_MSG(cp, iSize));
}
