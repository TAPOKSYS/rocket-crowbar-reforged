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
#ifndef CONST_H
#define CONST_H

#include <cstdint>


#define	FL_FLY					(1<<0)
#define	FL_SWIM					(1<<1)
#define	FL_CONVEYOR				(1<<2)
#define	FL_CLIENT				(1<<3)
#define	FL_INWATER				(1<<4)
#define	FL_MONSTER				(1<<5)
#define	FL_GODMODE				(1<<6)
#define	FL_NOTARGET				(1<<7)
#define	FL_SKIPLOCALHOST		(1<<8)
#define	FL_ONGROUND				(1<<9)
#define	FL_PARTIALGROUND		(1<<10)
#define	FL_WATERJUMP			(1<<11)
#define FL_FROZEN				(1<<12)
#define FL_FAKECLIENT			(1<<13)
#define FL_DUCKING				(1<<14)
#define FL_FLOAT				(1<<15)
#define FL_GRAPHED				(1<<16)

#define FL_IMMUNE_WATER			(1<<17)
#define	FL_IMMUNE_SLIME			(1<<18)
#define FL_IMMUNE_LAVA			(1<<19)

#define FL_ALWAYSTHINK			(1<<21)
#define FL_BASEVELOCITY			(1<<22)
#define FL_MONSTERCLIP			(1<<23)
#define FL_ONTRAIN				(1<<24)
#define FL_WORLDBRUSH			(1<<25)
#define FL_SPECTATOR            (1<<26)
#define FL_CUSTOMENTITY			(1<<29)
#define FL_KILLME				(1<<30)
#define FL_DORMANT				(1<<31)

enum : std::uint8_t
{
	FTRACE_SIMPLEBOX = (1<<0)
};

enum : std::uint8_t
{
	WALKMOVE_NORMAL = 0,
	WALKMOVE_WORLDONLY = 1,
	WALKMOVE_CHECKONLY = 2
};

enum : std::uint8_t
{
	MOVETYPE_NONE = 0,
	MOVETYPE_WALK = 3,
	MOVETYPE_STEP = 4,
	MOVETYPE_FLY = 5,
	MOVETYPE_TOSS = 6,
	MOVETYPE_PUSH = 7,
	MOVETYPE_NOCLIP = 8,
	MOVETYPE_FLYMISSILE = 9,
	MOVETYPE_BOUNCE = 10,
	MOVETYPE_BOUNCEMISSILE = 11,
	MOVETYPE_FOLLOW = 12,
	MOVETYPE_PUSHSTEP = 13
};

enum : std::uint8_t
{
	SOLID_NOT = 0,
	SOLID_TRIGGER = 1,
	SOLID_BBOX = 2,
	SOLID_SLIDEBOX = 3,
	SOLID_BSP = 4
};

enum : std::uint8_t
{
	DEAD_NO = 0,
	DEAD_DYING = 1,
	DEAD_DEAD = 2,
	DEAD_RESPAWNABLE = 3,
	DEAD_DISCARDBODY = 4
};

#define	DAMAGE_NO				0
#define	DAMAGE_YES				1
#define	DAMAGE_AIM				2

enum : std::uint8_t
{
	EF_BRIGHTFIELD = 1,
	EF_MUZZLEFLASH = 2,
	EF_BRIGHTLIGHT = 4,
	EF_DIMLIGHT = 8,
	EF_INVLIGHT = 16,
	EF_NOINTERP = 32,
	EF_LIGHT = 64,
	EF_NODRAW = 128
};

enum : std::uint8_t
{
	EFLAG_SLERP = 1
};

enum : std::uint8_t
{
	TE_BEAMPOINTS = 0
};


enum : std::uint8_t
{
	TE_BEAMENTPOINT = 1
};


enum : std::uint8_t
{
	TE_GUNSHOT = 2
};


enum : std::uint8_t
{
	TE_EXPLOSION = 3,
	TE_EXPLFLAG_NONE = 0,
	TE_EXPLFLAG_NOADDITIVE = 1,
	TE_EXPLFLAG_NODLIGHTS = 2,
	TE_EXPLFLAG_NOSOUND = 4,
	TE_EXPLFLAG_NOPARTICLES = 8
};

enum : std::uint8_t
{
	TE_TAREXPLOSION = 4
};


enum : std::uint8_t
{
	TE_SMOKE = 5
};


enum : std::uint8_t
{
	TE_TRACER = 6
};


enum : std::uint8_t
{
	TE_LIGHTNING = 7
};


enum : std::uint8_t
{
	TE_BEAMENTS = 8
};


enum : std::uint8_t
{
	TE_SPARKS = 9
};


enum : std::uint8_t
{
	TE_LAVASPLASH = 10
};


enum : std::uint8_t
{
	TE_TELEPORT = 11
};


enum : std::uint8_t
{
	TE_EXPLOSION2 = 12
};


enum : std::uint8_t
{
	TE_BSPDECAL = 13
};


enum : std::uint8_t
{
	TE_IMPLOSION = 14
};


enum : std::uint8_t
{
	TE_SPRITETRAIL = 15
};


enum : std::uint8_t
{
	TE_BEAM = 16
};

enum : std::uint8_t
{
	TE_SPRITE = 17
};


enum : std::uint8_t
{
	TE_BEAMSPRITE = 18
};


enum : std::uint8_t
{
	TE_BEAMTORUS = 19
};


enum : std::uint8_t
{
	TE_BEAMDISK = 20
};


enum : std::uint8_t
{
	TE_BEAMCYLINDER = 21
};


enum : std::uint8_t
{
	TE_BEAMFOLLOW = 22
};


enum : std::uint8_t
{
	TE_GLOWSPRITE = 23
};


enum : std::uint8_t
{
	TE_BEAMRING = 24
};


enum : std::uint8_t
{
	TE_STREAK_SPLASH = 25
};


enum : std::uint8_t
{
	TE_BEAMHOSE = 26
};

enum : std::uint8_t
{
	TE_DLIGHT = 27
};


enum : std::uint8_t
{
	TE_ELIGHT = 28
};


enum : std::uint8_t
{
	TE_TEXTMESSAGE = 29
};



enum : std::uint8_t
{
	TE_KILLBEAM = 99
};


enum : std::uint8_t
{
	TE_LARGEFUNNEL = 100
};


enum : std::uint8_t
{
	TE_BLOODSTREAM = 101
};


enum : std::uint8_t
{
	TE_SHOWLINE = 102
};


enum : std::uint8_t
{
	TE_BLOOD = 103
};


enum : std::uint8_t
{
	TE_DECAL = 104
};


enum : std::uint8_t
{
	TE_FIZZ = 105
};


enum : std::uint8_t
{
	TE_MODEL = 106
};


enum : std::uint8_t
{
	TE_EXPLODEMODEL = 107
};


enum : std::uint8_t
{
	TE_BREAKMODEL = 108
};


enum : std::uint8_t
{
	TE_GUNSHOTDECAL = 109
};


enum : std::uint8_t
{
	TE_SPRITE_SPRAY = 110
};


enum : std::uint8_t
{
	TE_ARMOR_RICOCHET = 111
};


enum : std::uint8_t
{
	TE_PLAYERDECAL = 112
};


enum : std::uint8_t
{
	TE_BUBBLES = 113
};


enum : std::uint8_t
{
	TE_BUBBLETRAIL = 114
};


enum : std::uint8_t
{
	TE_BLOODSPRITE = 115
};


enum : std::uint8_t
{
	TE_WORLDDECAL = 116
};


enum : std::uint8_t
{
	TE_WORLDDECALHIGH = 117
};


enum : std::uint8_t
{
	TE_DECALHIGH = 118
};


enum : std::uint8_t
{
	TE_PROJECTILE = 119
};


enum : std::uint8_t
{
	TE_SPRAY = 120
};


enum : std::uint8_t
{
	TE_PLAYERSPRITES = 121
};


enum : std::uint8_t
{
	TE_PARTICLEBURST = 122
};


enum : std::uint8_t
{
	TE_FIREFIELD = 123,
	TEFIRE_FLAG_ALLFLOAT = 1,
	TEFIRE_FLAG_SOMEFLOAT = 2,
	TEFIRE_FLAG_LOOP = 4,
	TEFIRE_FLAG_ALPHA = 8,
	TEFIRE_FLAG_PLANAR = 16
};

enum : std::uint8_t
{
	TE_PLAYERATTACHMENT = 124
};


enum : std::uint8_t
{
	TE_KILLPLAYERATTACHMENTS = 125
};


enum : std::uint8_t
{
	TE_MULTIGUNSHOT = 126
};


enum : std::uint8_t
{
	TE_USERTRACER = 127
};


enum : std::uint8_t
{
	MSG_BROADCAST = 0,
	MSG_ONE = 1,
	MSG_ALL = 2,
	MSG_INIT = 3,
	MSG_PVS = 4,
	MSG_PAS = 5,
	MSG_PVS_R = 6,
	MSG_PAS_R = 7,
	MSG_ONE_UNRELIABLE = 8
};

enum : std::int8_t
{
	CONTENTS_EMPTY = (-1),
	CONTENTS_SOLID = (-2),
	CONTENTS_WATER = (-3),
	CONTENTS_SLIME = (-4),
	CONTENTS_LAVA = (-5),
	CONTENTS_SKY = (-6)
};












enum : std::int8_t
{
	CONTENTS_LADDER = (-16)
};

enum : std::int8_t
{
	CONTENT_EMPTY = (-1),
	CONTENT_SOLID = (-2),
	CONTENT_WATER = (-3),
	CONTENT_SLIME = (-4),
	CONTENT_LAVA = (-5),
	CONTENT_SKY = (-6)
};

enum : std::uint8_t
{
	CHAN_AUTO = 0,
	CHAN_WEAPON = 1,
	CHAN_VOICE = 2,
	CHAN_ITEM = 3,
	CHAN_BODY = 4,
	CHAN_STREAM = 5,
	CHAN_STATIC = 6
};

enum : std::uint8_t
{
	ATTN_NONE = 0
};

#define	ATTN_NORM		0.8f
#define ATTN_IDLE		2.0f
#define ATTN_STATIC		1.25f

enum : std::uint8_t
{
	PITCH_NORM = 100,
	PITCH_LOW = 95,
	PITCH_HIGH = 120
};

#define VOL_NORM		1.0f

enum : std::uint8_t
{
	PLAT_LOW_TRIGGER = 1
};

enum : std::uint8_t
{
	SF_TRAIN_WAIT_RETRIGGER = 1,
	SF_TRAIN_PASSABLE = 8
};

#ifndef IN_BUTTONS_H
#include "in_buttons.h"
#endif


enum : std::uint8_t
{
	BREAK_TYPEMASK = 0x4F,
	BREAK_GLASS = 0x01,
	BREAK_METAL = 0x02,
	BREAK_FLESH = 0x04,
	BREAK_WOOD = 0x08
};

enum : std::uint8_t
{
	BREAK_SMOKE = 0x10,
	BREAK_TRANS = 0x20,
	BREAK_CONCRETE = 0x40,
	BREAK_2 = 0x80
};


#define BOUNCE_GLASS	BREAK_GLASS
#define	BOUNCE_METAL	BREAK_METAL
#define BOUNCE_FLESH	BREAK_FLESH
#define BOUNCE_WOOD		BREAK_WOOD

enum : std::uint8_t
{
	BOUNCE_SHRAP = 0x10,
	BOUNCE_SHELL = 0x20
};

#define	BOUNCE_CONCRETE BREAK_CONCRETE

enum : std::uint8_t
{
	BOUNCE_SHOTSHELL = 0x80
};

enum : std::uint8_t
{
	TE_BOUNCE_NULL = 0,
	TE_BOUNCE_SHELL = 1,
	TE_BOUNCE_SHOTSHELL = 2
};

enum : std::uint8_t
{
	kRenderNormal,
	kRenderTransColor,
	kRenderTransTexture,
	kRenderGlow,
	kRenderTransAlpha,
	kRenderTransAdd,
};

enum : std::uint8_t
{
	kRenderFxNone = 0,
	kRenderFxPulseSlow,
	kRenderFxPulseFast,
	kRenderFxPulseSlowWide,
	kRenderFxPulseFastWide,
	kRenderFxFadeSlow,
	kRenderFxFadeFast,
	kRenderFxSolidSlow,
	kRenderFxSolidFast,
	kRenderFxStrobeSlow,
	kRenderFxStrobeFast,
	kRenderFxStrobeFaster,
	kRenderFxFlickerSlow,
	kRenderFxFlickerFast,
	kRenderFxNoDissipation,
	kRenderFxDistort,
	kRenderFxHologram,
	kRenderFxDeadPlayer,
	kRenderFxExplode,
	kRenderFxGlowShell,
	kRenderFxClampMinScale,
};

typedef int	func_t;
typedef int	string_t;

typedef unsigned char 		byte;
typedef unsigned short 		word;
#define _DEF_BYTE_

#undef true
#undef false

#ifndef __cplusplus
typedef enum { false, true }	qboolean;
#else
typedef int qboolean;
#endif

typedef struct
{
	byte r, g, b;
} color24;

typedef struct
{
	unsigned r, g, b, a;
} colorVec;

#ifdef _WIN32
#pragma pack(push,2)
#endif

typedef struct
{
	unsigned short r, g, b, a;
} PackedColorVec;

#ifdef _WIN32
#pragma pack(pop)
#endif
typedef struct link_s
{
	link_s* prev, * next;
} link_t;

typedef struct edict_s edict_t;

typedef struct
{
	vec3_t	normal;
	float	dist;
} plane_t;

typedef struct
{
	qboolean	allsolid;
	qboolean	startsolid;
	qboolean	inopen, inwater;
	float	fraction;
	vec3_t	endpos;
	plane_t	plane;
	edict_t* ent;
	int		hitgroup;
} trace_t;

#endif
