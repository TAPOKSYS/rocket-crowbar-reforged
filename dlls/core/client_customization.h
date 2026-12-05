/***
 *
 *	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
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

#ifndef CLIENT_CUSTOMIZATION_H
#define CLIENT_CUSTOMIZATION_H

#ifndef MAX_CLIENTS
#define MAX_CLIENTS 32
#endif

class CBasePlayer;
struct edict_s;
typedef struct edict_s edict_t;
struct customization_s;
typedef struct customization_s customization_t;

int ValidateCustomDecalFrames( int nFrames );

class CPlayerCustomizationBuffer
{
  public:
	static void Init( void );
	static void Reset( void );

	static int GetPendingDecalFrames( int clientIndex );
	static void SetPendingDecalFrames( int clientIndex, int frames );
	static void ClearPendingDecalFrames( int clientIndex );
	static void ClearAll( void );

	static void ApplyPendingDecalFrames( int clientIndex, CBasePlayer *pPlayer );

	static void HandlePlayerCustomization( edict_t *pEntity, customization_t *pCust );
};

#endif
