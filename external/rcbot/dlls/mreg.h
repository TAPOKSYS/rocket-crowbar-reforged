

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

#ifndef MREG_H
#define MREG_H

#include "types_meta.h"

enum : std::uint8_t
{
	REG_CMD_GROWSIZE = 32,
	REG_CVAR_GROWSIZE = 64
};

enum : std::uint8_t
{
	WIDTH_MAX_REG = 4
};

enum : std::uint16_t
{
	MAX_REG_MSGS = 256
};

typedef enum : std::uint8_t
{
	RG_INVALID,
	RG_VALID,
} REG_STATUS;

typedef void (*REG_CMD_FN) ();


class MRegCmd {
	friend class MRegCmdList;
	private:
		int index;
	public:
		char *name;
		REG_CMD_FN pfnCmd;
		int plugid;
		REG_STATUS status;
		void init(int idx);
		mBOOL call();
};

class MRegCmdList {
	private:
		MRegCmd *mlist;
		int size;
		int endlist;
		void operator=(const MRegCmdList &src);
		MRegCmdList(const MRegCmdList &src);

	public:
		MRegCmdList();

		MRegCmd *find(const char *findname);
		MRegCmd *add(const char *addname);
		void disable(int plugin_id);
		void show();
		void show(int plugin_id);
};

class MRegCvar {
	friend class MRegCvarList;
	private:
		int index;
	public:
		cvar_t *data;
		int plugid;
		REG_STATUS status;
		void init(int idx);
		mBOOL set(cvar_t *src);
};


class MRegCvarList {
	private:
		MRegCvar *vlist;
		int size;
		int endlist;
		void operator=(const MRegCvarList &src);
		MRegCvarList(const MRegCvarList &src);

	public:
		MRegCvarList();

		MRegCvar *add(const char *addname);
		MRegCvar *find(const char *findname);
		void disable(int plugin_id);
		void show();
		void show(int plugin_id);
};

class MRegMsg {
	friend class MRegMsgList;
	private:
		int index;
	public:
		const char *name;
		int msgid;
		int size;
};

class MRegMsgList {
	private:
		MRegMsg mlist[MAX_REG_MSGS];
		int size;
		int endlist;

	public:
		MRegMsgList();

		MRegMsg *add(const char *addname, int addmsgid, int addsize);
		MRegMsg *find(const char *findname);
		MRegMsg *find(int findmsgid);
		void show();
};

#endif
