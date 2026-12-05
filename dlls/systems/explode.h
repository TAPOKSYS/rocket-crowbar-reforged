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
#ifndef EXPLODE_H
#define EXPLODE_H

#include "ai/basemonster.h"

#define SF_ENVEXPLOSION_NODAMAGE ( 1 << 0 )
#define SF_ENVEXPLOSION_REPEATABLE ( 1 << 1 )
#define SF_ENVEXPLOSION_NOFIREBALL ( 1 << 2 )
#define SF_ENVEXPLOSION_NOSMOKE ( 1 << 3 )
#define SF_ENVEXPLOSION_NODECAL ( 1 << 4 )
#define SF_ENVEXPLOSION_NOSPARKS ( 1 << 5 )

extern DLL_GLOBAL short g_sModelIndexFireball;
extern DLL_GLOBAL short g_sModelIndexSmoke;

extern void ExplosionCreate( const Vector &center, const Vector &angles, edict_t *pOwner, int magnitude, BOOL doDamage );

class CEnvExplosion : public CBaseMonster
{
  public:
	void Spawn();
	void EXPORT Smoke( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	int m_iMagnitude;
	int m_spriteScale;
};

#endif
