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
#ifndef PROJECTILE_BOLT_H
#define PROJECTILE_BOLT_H

#include "core/cbase.h"

#define BOLT_AIR_VELOCITY 2000
#define BOLT_WATER_VELOCITY 1000

enum bolt_type_e
{
	BOLT_EXPLOSIVE = 0,
	BOLT_GAS,
	BOLT_SHARD,
};

class CCrossbowBolt : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	int Classify( void );
	void EXPORT BubbleThink( void );
	void EXPORT BoltTouch( CBaseEntity *pOther );
	void EXPORT ExplodeThink( void );

	int m_iTrail;

	static CCrossbowBolt *BoltCreate( void );

	void Stick( CBaseEntity *pOther );
	void EXPORT FuseThink( void );
	void Shatter( void );
	void ReleaseGas( void );

	int m_iType;
	BOOL m_bPowerUp;
	BOOL m_bStuckAlive;
	EHANDLE m_hStuck;
	Vector m_vecStuck;
	Vector m_vecDir;
	float m_flBlast;
	float m_flBeep;
};

#endif
