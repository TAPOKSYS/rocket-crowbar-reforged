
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

#include <extdll.h>

#include "thread_logparse.h"
#include "mqueue.h"
#include "metamod.h"
#include "support_meta.h"
#include "log_meta.h"
#include "osdep.h"


MLogmsgQueue *LogQueue;
MFuncQueue *HookQueue;

THREAD_T logparse_thread_id;


void startup_logparse_thread(void) {
	int ret;

	LogQueue = new MLogmsgQueue(MAX_QUEUE_SIZE);
	HookQueue = new MFuncQueue(MAX_QUEUE_SIZE);

	ret=THREAD_CREATE(&logparse_thread_id, logparse_handler);
	if(ret != THREAD_OK) {
		META_ERROR("Couldn't start thread for log parsing!  Exiting...");
		do_exit(1);
	}
}

void WINAPI logparse_handler(void) {
	const char *msg;
	event_args_t *evargs;
	while(1) {
		msg=LogQueue->pop();

		evargs=parse_event_args(msg);

		if(evargs && evargs->evtype != EV_NONE)
			Hooks->enqueue(HookQueue, H_EVENT, evargs, msg);

		if(evargs && evargs->action)
			Hooks->enqueue(HookQueue, H_TRIGGER, evargs, msg);

		Hooks->enqueue(HookQueue, H_STRING, evargs, msg);

#if 0
		Hooks->enqueue(HookQueue, H_REGEX, evargs, msg);
#endif
	}
}

event_args_t *parse_event_args(const char *logline) {
	event_args_t *args;
	char *cp, *begin, *end;
	int len;

	args=(event_args_t *) malloc(sizeof(event_args_t));
	if(!args) 
		return(NULL);
	memset(args, 0, sizeof(*args));

	args->buf=strdup(logline);
	if(!args->buf) 
		return(NULL);
	cp=args->buf;

	args->player=parse_player(cp, &len);
	cp+=len;


	if(strnmatch(cp, "triggered ", 10)) {
		cp+=10;
		args->action=parse_quoted(cp, &len);
		cp+=len;
	}
	else if(strnmatch(cp, "killed ", 7)) {
		cp+=7;
		args->target=parse_player(cp, &len);
		if(strmatch(args->player->team, args->target->team)) {
			args->action="team_kill";
			args->evtype=EV_TEAM_KILL;
		}
		else {
			args->action="kill";
		}
		cp+=len;
	}
	else if(strnmatch(cp, "committed suicide", 17)) {
		cp+=17;
		args->action="suicide";
		cp+=strspn(cp, " ");
		args->evtype=EV_PLAYER_SUICIDE;
	}
	else if(strnmatch(cp, "joined team ", 12)) {
		cp+=12;
		args->action="join_team";
		args->target=(event_player_t *) malloc(sizeof(event_player_t));
		if(args->target) {
			memset(args->target, 0, sizeof(event_player_t));
			args->target->team=parse_quoted(cp, &len);
			cp+=len;
		}
		args->evtype=EV_PLAYER_JOIN_TEAM;
	}
	else if(strnmatch(cp, "changed role to ", 16)) {
		cp+=16;
		args->action="change_role";
		args->with=parse_quoted(cp, &len);
		cp+=len;
		args->evtype=EV_PLAYER_CHANGE_ROLE;
	}
	else if(strnmatch(cp, "scored ", 7)) {
		cp+=7;
		if(args->player && args->player->team && !args->player->name) {
			args->action="team_score";
			args->evtype=EV_TEAM_SCORE;
		}
		else {
			args->action="score";
		}
		cp+=strspn(cp, " ");
	}
	else {
		begin=cp;
		end=strchr(begin, '"')-1;
		len=end-begin;
		if(len > 0) {
			*end='\0';
			args->action=begin;
			cp=end+1;
			cp+=strspn(cp, " ");
		}
	}


	if(strnmatch(cp, "against ", 8)) {
		cp+=8;
		args->target=parse_player(cp, &len);
		cp+=len;
	}

	if(strnmatch(cp, "with ", 5)) {
		cp+=5;
		args->with=parse_quoted(cp, &len);
		if(strmatch(args->action, "kill")) {
			args->action="weapon_kill";
			args->evtype=EV_WEAPON_KILL;
		}
		cp+=len;
	}

	return(args);
}

event_player_t *parse_player(char *start, int *retlen) {
	char *cp, *begin, *end;
	int len;
	event_player_t *pl;

	pl=(event_player_t *) malloc(sizeof(event_player_t));
	if(!pl) 
		return(NULL);
	memset(pl, 0, sizeof(event_player_t));

	cp=start;
	*retlen=0;
	cp+=strspn(cp, " ");

	if(strnmatch(cp, "World", 5)) {
		begin=cp;
		end=begin+5;
		len=end-begin;

		*end='\0';
		pl->team=begin;
		*retlen=end-start+strspn(end, " ");
		return(pl);
	}
	else if(strnmatch(cp, "Team ", 5)) {
		begin=strchr(cp+5, '"')+1;
		end=strchr(begin, '"');
		len=end-begin;
		if(len <= 0)
			return(pl);

		*end='\0';
		pl->team=begin;
		*retlen=end-start+strspn(end, " ");
		return(pl);
	}
	else if(cp[0] == '"') {
		begin=cp+1;
		end=strchr(begin, '<');
		len=end-begin;
		if(len <= 0) {
			*retlen=begin-1-start;
			return(pl);
		}
		*end='\0';
		pl->name=begin;

		begin=end+1;
		end=strchr(begin, '>');
		len=end-begin;
		if(len <= 0) {
			*retlen=begin-1-start;
			return(pl);
		}
		*end='\0';
		pl->userid=atoi(begin);

		begin=strchr(end+1, '<')+1;
		end=strchr(begin, '>');
		len=end-begin;
		if(len <= 0) {
			*retlen=begin-1-start;
			return(pl);
		}
		*end='\0';
		pl->wonid=atoi(begin);

		begin=strchr(end+1, '<')+1;
		end=strchr(begin, '>');
		len=end-begin;
		if(len <= 0) {
			*retlen=begin-1-start;
			return(pl);
		}
		*end='\0';
		pl->team=begin;

		*retlen=end-start+strspn(end, " ");
		return(pl);
	}
	else {
		free(pl);
		return(NULL);
	}
}

char *parse_quoted(char *start, int *retlen) {
	char *cp, *begin, *end;
	int len;

	cp=start;
	*retlen=0;
	cp+=strspn(cp, " ");

	begin=strchr(cp, '"')+1;
	end=strchr(begin, '"');
	len=end-begin;
	if(len <= 0)
		return(NULL);
	*end='\0';
	*retlen=end-start+strspn(end, " ");
	return(begin);
}

#endif
