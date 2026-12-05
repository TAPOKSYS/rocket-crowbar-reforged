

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

#ifndef MLIST_H
#define MLIST_H

#include "const.h"
#include "types_meta.h"
#include "mplugin.h"
#include "plinfo.h"

enum : std::uint8_t
{
	MAX_PLUGINS = 50,
	WIDTH_MAX_PLUGINS = 2
};


class MPluginList {
	public:
		char inifile[PATH_MAX];
		MPlugin plist[MAX_PLUGINS];
		int size;
		int endlist;

		MPluginList(const char *ifile);

		MPlugin *find(int pindex);
		MPlugin *find(const char *findpath);
		MPlugin *find(plid_t id);
		MPlugin *find_memloc(void *memptr);
		MPlugin *find_match(const char *prefix);
		MPlugin *add(MPlugin *padd);

		mBOOL ini_startup();
		mBOOL ini_refresh();
		mBOOL cmd_addload(const char *args);

		mBOOL load();
		mBOOL refresh(PLUG_LOADTIME now);
		void unpause_all();
		void retry_all(PLUG_LOADTIME now);
		void show();
		void show_client(edict_t *pEntity);
};

#endif
