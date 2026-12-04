/***
 *
 *	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
 *
 *	This product contains software technology licensed from Id
 *	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
 *	All Rights Reserved.
 *
 *   Use, distribution, and modification of this source code and/or resulting
 *   object code is restricted to non-commercial enhancements to products from
 *   Valve LLC.  All other use, distribution, or modification is prohibited
 *   without written permission from Valve LLC.
 *
 ****/
#ifndef WEAPON_DEFS_H
#define WEAPON_DEFS_H

#include "core/vector.h"

// Constant items
#define ITEM_HEALTHKIT 1
#define ITEM_ANTIDOTE 2
#define ITEM_SECURITY 3
#define ITEM_BATTERY 4

// Weapon IDs
#define WEAPON_NONE 0
#define WEAPON_CROWBAR 1
#define WEAPON_GLOCK 2
#define WEAPON_PYTHON 3
#define WEAPON_MP5 4
#define WEAPON_CHAINGUN 5
#define WEAPON_CROSSBOW 6
#define WEAPON_SHOTGUN 7
#define WEAPON_RPG 8
#define WEAPON_GAUSS 9
#define WEAPON_EGON 10
#define WEAPON_HORNETGUN 11
#define WEAPON_HANDGRENADE 12
#define WEAPON_TRIPMINE 13
#define WEAPON_SATCHEL 14
#define WEAPON_SNARK 15
#define WEAPON_LIGHTSABER 16

#define WEAPON_ALLWEAPONS ( ~( 1 << WEAPON_SUIT ) )
#define WEAPON_SUIT 31
#define MAX_WEAPONS 32
#define MAX_NORMAL_BATTERY 100

#define URANIUM_MAX_CARRY 100
#define _9MM_MAX_CARRY 250

#define WEAPON_NOCLIP -1

#define AMMO_URANIUMBOX_GIVE 20

#include "rcr/crowbar/inventory.h"
#include "rcr/lightsaber/inventory.h"
#include "rcr/glock/inventory.h"
#include "rcr/python/inventory.h"
#include "rcr/mp5/inventory.h"
#include "rcr/shotgun/inventory.h"
#include "rcr/crossbow/inventory.h"
#include "rcr/rpg/inventory.h"
#include "rcr/gauss/inventory.h"
#include "rcr/egon/inventory.h"
#include "rcr/hornetgun/inventory.h"
#include "rcr/grenade/inventory.h"
#include "rcr/satchel/inventory.h"
#include "rcr/tripmine/inventory.h"
#include "rcr/snark/inventory.h"

typedef enum
{
	BULLET_NONE = 0,
	BULLET_PLAYER_9MM,      // glock
	BULLET_PLAYER_MP5,      // mp5
	BULLET_PLAYER_357,      // python
	BULLET_PLAYER_BUCKSHOT, // shotgun
	BULLET_PLAYER_CROWBAR,  // crowbar swipe

	BULLET_MONSTER_9MM,
	BULLET_MONSTER_MP5,
	BULLET_MONSTER_12MM,
} Bullet;

// Item flags
#define ITEM_FLAG_SELECTONEMPTY 1
#define ITEM_FLAG_NOAUTORELOAD 2
#define ITEM_FLAG_NOAUTOSWITCHEMPTY 4
#define ITEM_FLAG_LIMITINWORLD 8
#define ITEM_FLAG_EXHAUSTIBLE 16 // A player can totally exhaust their ammo supply and lose this weapon
#define ITEM_FLAG_NOAUTOSWITCHTO 32

#define WEAPON_IS_ONTARGET 0x40

typedef struct
{
	int iSlot;
	int iPosition;
	const char *pszAmmo1; // ammo 1 type
	int iMaxAmmo1;        // max ammo 1
	const char *pszAmmo2; // ammo 2 type
	int iMaxAmmo2;        // max ammo 2
	const char *pszName;
	int iMaxClip;
	int iId;
	int iFlags;
	int iWeight; // value used to determine this weapon's importance in autoselection
} ItemInfo;

typedef struct
{
	const char *pszName;
	int iId;
} AmmoInfo;

// Sound volume and flash constants
#define LOUD_GUN_VOLUME 1000
#define NORMAL_GUN_VOLUME 600
#define QUIET_GUN_VOLUME 200

#define BRIGHT_GUN_FLASH 512
#define NORMAL_GUN_FLASH 256
#define DIM_GUN_FLASH 128

#define BIG_EXPLOSION_VOLUME 2048
#define NORMAL_EXPLOSION_VOLUME 1024
#define SMALL_EXPLOSION_VOLUME 512

#define WEAPON_ACTIVITY_VOLUME 64

// Vector dispersion cones
#define VECTOR_CONE_1DEGREES Vector( 0.00873, 0.00873, 0.00873 )
#define VECTOR_CONE_2DEGREES Vector( 0.01745, 0.01745, 0.01745 )
#define VECTOR_CONE_3DEGREES Vector( 0.02618, 0.02618, 0.02618 )
#define VECTOR_CONE_4DEGREES Vector( 0.03490, 0.03490, 0.03490 )
#define VECTOR_CONE_5DEGREES Vector( 0.04362, 0.04362, 0.04362 )
#define VECTOR_CONE_6DEGREES Vector( 0.05234, 0.05234, 0.05234 )
#define VECTOR_CONE_7DEGREES Vector( 0.06105, 0.06105, 0.06105 )
#define VECTOR_CONE_8DEGREES Vector( 0.06976, 0.06976, 0.06976 )
#define VECTOR_CONE_9DEGREES Vector( 0.07846, 0.07846, 0.07846 )
#define VECTOR_CONE_10DEGREES Vector( 0.08716, 0.08716, 0.08716 )
#define VECTOR_CONE_15DEGREES Vector( 0.13053, 0.13053, 0.13053 )
#define VECTOR_CONE_20DEGREES Vector( 0.17365, 0.17365, 0.17365 )

#endif // WEAPON_DEFS_H
