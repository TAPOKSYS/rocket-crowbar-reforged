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

	void Fire( const Vector &vecSrc, const Vector &vecDir );
	void Impact( CBaseEntity *pOther, TraceResult &tr );
	void Stick( void );
	void EXPORT FuseThink( void );
	void Shatter( void );
	void ReleaseGas( void );

	int m_iType;
	BOOL m_bPowerUp;
	EHANDLE m_hDirectHit;
	Vector m_vecDir;
};

#endif
