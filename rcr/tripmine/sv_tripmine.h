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
#ifndef PROJECTILE_TRIPMINE_H
#define PROJECTILE_TRIPMINE_H

#include "weapons/projectile_grenade.h"
#include "systems/effects.h"

#ifndef CLIENT_DLL

#define TRIP_BOUNCES     5
#define TRIP_WALLS       4
#define TRIP_PUNCH_DIST  8192
#define TRIP_SEGMENTS    ( TRIP_BOUNCES + 1 )
#define TRIP_GLOWS       ( TRIP_WALLS * 2 )

class CTripmineGrenade : public CGrenade
{
  public:
	void Spawn( void );
	void Precache( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );

	void EXPORT PowerupThink( void );
	void EXPORT TraceThink( void );
	void EXPORT ExplodeThink( void );
	void Killed( entvars_t *pevAttacker, int iGib );

	void KillBeam( void );
	void UpdateOnRemove( void );
	BOOL CheckAttach( void );
	void TurnIntoWeapon( void );

	virtual void BeamColor( int &r, int &g, int &b ) { r = 255; g = 0; b = 0; }
	virtual void BeamUpdate( void );
	virtual int AmmoCost( void ) { return 1; }

	void SetSegment( int i, const Vector &vecFrom, const Vector &vecTo );
	void EndSegments( int iUsed );
	BOOL Hurts( CBaseEntity *pHit );
	void BeamHurt( CBaseEntity *pHit, TraceResult &tr, const Vector &vecDir );

	float m_flPowerUp;
	float m_flDie;
	float m_flNextHurt;
	Vector m_vecDir;
	EHANDLE m_hOwner;
	EHANDLE m_hSurface;
	BOOL m_bOnWorld;
	Vector m_posSurface;
	Vector m_angleSurface;

	CBeam *m_pBeams[TRIP_SEGMENTS];
	Vector m_vecFrom[TRIP_SEGMENTS];
	Vector m_vecTo[TRIP_SEGMENTS];
	int m_iSegments;
};
#endif

#endif
