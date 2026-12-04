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
#ifndef PROJECTILE_SATCHEL_H
#define PROJECTILE_SATCHEL_H

#include "core/cbase.h"

class CBasePlayer;

class CSatchelCharge : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );

	void EXPORT LureTouch( CBaseEntity *pOther );
	void EXPORT LureThink( void );

	void SetKind( int iKind, float flDamage );
	void Deactivate( void );

	float m_flBorn;
	float m_flWeaken;
	bool m_bFromStash;

  private:
	void Explode( void );
};

bool Satchel_IsOwnLure( edict_t *pEnt, edict_t *pHost );

const char *Satchel_KillName( entvars_t *pevInflictor );

void Satchel_ThrowMedkit( CBasePlayer *pOwner );
int Satchel_ThrowStash( CBasePlayer *pOwner, float flWeaken );
void DeactivateSatchels( CBasePlayer *pOwner );

#endif
