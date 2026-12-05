/***
*
*	Copyright (c) 1999, Valve LLC. All rights reserved.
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

#ifndef CUSTOM_H
#define CUSTOM_H
#ifdef _WIN32
#pragma once
#endif

enum : std::uint8_t
{
	MAX_QPATH = 64
};

typedef enum : std::uint8_t
{
	t_sound = 0,
	t_skin,
	t_model,
	t_decal,
	t_generic,
	t_eventscript
} resourcetype_t;

enum : std::uint8_t
{
	t_world = 6
};

typedef struct
{
	int				size;
} _resourceinfo_t;

typedef struct resourceinfo_s
{
	_resourceinfo_t info[7];
} resourceinfo_t;

enum : std::uint8_t
{
	RES_FATALIFMISSING = (1<<0),
	RES_WASMISSING = (1<<1),
	RES_CUSTOM = (1<<2),
	RES_REQUESTED = (1<<3)
};

#include "crc.h"

typedef struct resource_s
{
	char              szFileName[MAX_QPATH];
	resourcetype_t    type;
	int               nIndex;
	int               nDownloadSize;
	unsigned char     ucFlags;

	unsigned char     rgucMD5_hash[16];
	unsigned char     playernum;

	unsigned char	  rguc_reserved[32];
	resource_s* pNext;
	resource_s* pPrev;
} resource_t;

typedef struct customization_s
{
	qboolean bInUse;
	resource_t resource;
	qboolean bTranslated;
	int        nUserData1;
	int        nUserData2;
	void* pInfo;
	void* pBuffer;
	customization_s* pNext;
} customization_t;

enum : std::uint8_t
{
	FCUST_FROMHPAK = ( 1<<0 ),
	FCUST_WIPEDATA = ( 1<<1 ),
	FCUST_IGNOREINIT = (1<<2 )
};

void		COM_ClearCustomizationList(customization_s* pHead, qboolean bCleanDecals);
qboolean	COM_CreateCustomization(customization_s* pListHead, resource_s* pResource, int playernumber, int flags,
	customization_s** pCustomization, int* nLumps);
int			COM_SizeofResourceList(resource_s* pList, resourceinfo_s* ri);

#endif