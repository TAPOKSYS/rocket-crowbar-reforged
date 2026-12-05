
#ifdef UNFINISHED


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

#ifndef MHOOK_H
#define MHOOK_H

#include "plinfo.h"
#include "types_meta.h"
#include "osdep.h"

#define MAX_HOOKS	100

typedef enum {
	EV_NONE = 0,
	EV_PLAYER_CONNECT,
	EV_PLAYER_ENTER,
	EV_PLAYER_LEAVE,
	EV_PLAYER_SPAWN,
	EV_PLAYER_DEATH,
	EV_PLAYER_CHANGE_NAME,
	EV_PLAYER_JOIN_TEAM,
	EV_PLAYER_SUICIDE,
	EV_PLAYER_CHANGE_ROLE,
	EV_TEAM_KILL,
	EV_WEAPON_KILL,
	EV_TEAM_SCORE,
} game_event_t;

typedef struct {
	char *name;
	int userid;
	int wonid;
	char *team;
} event_player_t;

typedef struct {
	game_event_t evtype;
	char *buf;
	event_player_t *player;	
	char *action;
	event_player_t *target;
	char *with;
} event_args_t;

typedef		void (*event_func_t)	(game_event_t event, event_args_t *args, 
		const char *logline);
typedef		void (*logmatch_func_t)	(const char *pattern, event_args_t *args, 
		const char *logline);

typedef enum {
	H_NONE = 0,
	H_EVENT,
	H_TRIGGER,
	H_STRING,
	H_REGEX,
} hook_t;


class MHook {
	friend class MHookList;
	friend class MFuncQueue;
	private:
		int index;
		hook_t type;
		plid_t plid;
		int pl_index;
		void *pfnHandle;
		game_event_t event;
		const char *match;
		MHook(const MHook &src);
		void operator=(const MHook &src);
		MHook(void);
		MHook(int idx, plid_t pid, game_event_t evt, event_func_t pfn);
		MHook(int idx, plid_t pid, hook_t tp, const char *cp, logmatch_func_t pfn);
		mBOOL call(event_args_t *args, const char *logline);
		mBOOL enqueue(MFuncQueue *mfq, event_args_t *args, const char *logline);
	public:
};


class MHookList {
	private:
		MHook *hlist[MAX_HOOKS];
		int size;
		int endlist;
		MUTEX_T mx_hlist;
		int MXlock(void) { return(MUTEX_LOCK(&mx_hlist)); };
		int MXunlock(void) { return(MUTEX_UNLOCK(&mx_hlist)); };
	public:
		MHookList(void);
		int add(plid_t plid, game_event_t event, event_func_t pfnHandle);
		int add(plid_t plid, hook_t type, const char *match, 
				logmatch_func_t pfnHandle);
		mBOOL remove(plid_t plid, int hindex);
		int remove_all(plid_t plid);
		mBOOL call(event_args_t *args, const char *logline);
		mBOOL enqueue(MFuncQueue *mfq, hook_t htype, event_args_t *evargs, 
				const char *logline);
		char *str_htype(hook_t htype);
};

#endif

#endif
