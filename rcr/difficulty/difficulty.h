#pragma once

#include <string.h>
enum { DIFF_MSG_HELLO = 0, DIFF_MSG_OPEN = 1, DIFF_MSG_BOTS = 2, DIFF_MSG_OPEN_BOTS = 3 };
enum { DIFF_CATALOG_RESET = 0, DIFF_CATALOG_ACTIVE_BOTS = 253, DIFF_CATALOG_TEST_MODE = 254, DIFF_CATALOG_SWITCHES = 255 };
enum { DIFF_BIT_SHOOT = 0, DIFF_WEAPON_LIMIT = 31, DIFF_BIT_FREEZE = 31 };

constexpr int DIFF_WEAPON_KEY_CAPACITY = 128;
constexpr char DIFF_WEAPON_CVAR_PREFIX[] = "rcbot_weapon_";
constexpr int DIFF_WEAPON_CVAR_CAPACITY = DIFF_WEAPON_KEY_CAPACITY + sizeof( DIFF_WEAPON_CVAR_PREFIX ) - 1;

inline const char *Difficulty_WeaponKey( const char *classname )
{
	if ( !classname || strncmp( classname, "weapon_", 7 ) != 0 || !classname[7] )
		return nullptr;
	const char *key = classname + 7;
	if ( strcmp( key, "9mmhandgun" ) == 0 || strcmp( key, "glock" ) == 0 )
		return "glock";
	if ( strcmp( key, "9mmAR" ) == 0 || strcmp( key, "mp5" ) == 0 )
		return "mp5";
	if ( strcmp( key, "357" ) == 0 )
		return "python";
	return key;
}
