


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

#ifndef CONF_META_H
#define CONF_META_H

#include <cstdint>

#include "types_meta.h"

enum : std::uint16_t
{
	MAX_CONF_LEN = 1024
};

typedef enum : std::uint8_t
{
	CF_NONE=0,
	CF_INT,
	CF_BOOL,
	CF_STR,
	CF_PATH,
#if 0
	CF_CVAR,
	CF_CMD,
#endif
} cf_type_t;

typedef mBOOL (*SETOPT_FN) (char *key, char *value);

typedef struct option_s {
	char *name;
	cf_type_t type;
	void *dest;
	char *init;
} option_t;

class MConfig {
	private:
		option_t *list;
		char *filename;
		option_t *find(char *lookup);
		mBOOL set(option_t *setp, char *value);
		void operator=(const MConfig &src);
		MConfig(const MConfig &src);
	public:
		MConfig();
		int debuglevel;
		char *gamedll;
		char *plugins_file;
		char *exec_cfg;
		void init(option_t *global_options);
		mBOOL load(char *filename);
		mBOOL set(char *key, char *value);
		void show();
};

#endif
