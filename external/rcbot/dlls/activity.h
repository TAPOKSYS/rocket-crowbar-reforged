/***
*
*	Copyright (c) 1999, 2000 Valve LLC. All rights reserved.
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

#ifndef	ACTIVITY_H
#define	ACTIVITY_H


typedef enum : std::uint8_t
{
	ACT_RESET = 0,
	ACT_IDLE = 1,
	ACT_GUARD = 2,
	ACT_WALK = 3,
	ACT_RUN = 4,
	ACT_FLY = 5,
	ACT_SWIM = 6,
	ACT_HOP = 7,
	ACT_LEAP = 8,
	ACT_FALL = 9,
	ACT_LAND = 10,
	ACT_STRAFE_LEFT = 11,
	ACT_STRAFE_RIGHT = 12,
	ACT_ROLL_LEFT = 13,
	ACT_ROLL_RIGHT = 14,
	ACT_TURN_LEFT = 15,
	ACT_TURN_RIGHT = 16,
	ACT_CROUCH = 17,
	ACT_CROUCHIDLE = 18,
	ACT_STAND = 19,
	ACT_USE = 20,
	ACT_SIGNAL1 = 21,
	ACT_SIGNAL2 = 22,
	ACT_SIGNAL3 = 23,
	ACT_TWITCH = 24,
	ACT_COWER = 25,
	ACT_SMALL_FLINCH = 26,
	ACT_BIG_FLINCH = 27,
	ACT_RANGE_ATTACK1 = 28,
	ACT_RANGE_ATTACK2 = 29,
	ACT_MELEE_ATTACK1 = 30,
	ACT_MELEE_ATTACK2 = 31,
	ACT_RELOAD = 32,
	ACT_ARM = 33,
	ACT_DISARM = 34,
	ACT_EAT = 35,
	ACT_DIESIMPLE = 36,
	ACT_DIEBACKWARD = 37,
	ACT_DIEFORWARD = 38,
	ACT_DIEVIOLENT = 39,
	ACT_BARNACLE_HIT = 40,
	ACT_BARNACLE_PULL = 41,
	ACT_BARNACLE_CHOMP = 42,
	ACT_BARNACLE_CHEW = 43,
	ACT_SLEEP = 44,
	ACT_INSPECT_FLOOR = 45,
	ACT_INSPECT_WALL = 46,
	ACT_IDLE_ANGRY = 47,
	ACT_WALK_HURT = 48,
	ACT_RUN_HURT = 49,
	ACT_HOVER = 50,
	ACT_GLIDE = 51,
	ACT_FLY_LEFT = 52,
	ACT_FLY_RIGHT = 53,
	ACT_DETECT_SCENT = 54,
	ACT_SNIFF = 55,
	ACT_BITE = 56,
	ACT_THREAT_DISPLAY = 57,
	ACT_FEAR_DISPLAY = 58,
	ACT_EXCITED = 59,
	ACT_SPECIAL_ATTACK1 = 60,
	ACT_SPECIAL_ATTACK2 = 61,
	ACT_COMBAT_IDLE = 62,
	ACT_WALK_SCARED = 63,
	ACT_RUN_SCARED = 64,
	ACT_VICTORY_DANCE = 65,
	ACT_DIE_HEADSHOT = 66,
	ACT_DIE_CHESTSHOT = 67,
	ACT_DIE_GUTSHOT = 68,
	ACT_DIE_BACKSHOT = 69,
	ACT_FLINCH_HEAD = 70,
	ACT_FLINCH_CHEST = 71,
	ACT_FLINCH_STOMACH = 72,
	ACT_FLINCH_LEFTARM = 73,
	ACT_FLINCH_RIGHTARM = 74,
	ACT_FLINCH_LEFTLEG = 75,
	ACT_FLINCH_RIGHTLEG = 76,
} Activity;


typedef struct {
	int	type;
	char *name;
} activity_map_t;

extern activity_map_t activity_map[];


#endif
