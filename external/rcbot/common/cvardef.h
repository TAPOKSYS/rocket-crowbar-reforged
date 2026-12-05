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
#ifndef CVARDEF_H
#define CVARDEF_H

enum : std::uint16_t
{
	FCVAR_ARCHIVE = (1<<0),
	FCVAR_USERINFO = (1<<1),
	FCVAR_SERVER = (1<<2),
	FCVAR_EXTDLL = (1<<3),
	FCVAR_CLIENTDLL = (1<<4),
	FCVAR_PROTECTED = (1<<5),
	FCVAR_SPONLY = (1<<6),
	FCVAR_PRINTABLEONLY = (1<<7),
	FCVAR_UNLOGGED = (1<<8)
};

typedef struct cvar_s
{
	const char* name;
	const char* string;
	int		flags;
	float	value;
	cvar_s* next;
} cvar_t;
#endif