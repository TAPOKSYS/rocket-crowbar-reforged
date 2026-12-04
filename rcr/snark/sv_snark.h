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
#ifndef PROJECTILE_SNARK_H
#define PROJECTILE_SNARK_H

#include "weapons/projectile_grenade.h"

#define SQUEEK_DETONATE_DELAY 15.0

enum snark_type_e
{
	SNARK_PLAIN = 0,
	SNARK_LASER,
	SNARK_KAMIKAZE,
	SNARK_SWARM,
	SNARK_CHAIN,
};

class CBasePlayer;
BOOL Snark_Launch( CBasePlayer *pPlayer, int iType, const Vector &vecSpot, const Vector &vecForward, float flWeaken );

class CSqueakGrenade : public CGrenade
{
	void Spawn( void );
	void Precache( void );
	int Classify( void );
	void EXPORT SuperBounceTouch( CBaseEntity *pOther );
	void EXPORT HuntThink( void );
	int BloodColor( void ) { return BLOOD_COLOR_YELLOW; }
	void Killed( entvars_t *pevAttacker, int iGib );
	void GibMonster( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );

	static TYPEDESCRIPTION m_SaveData[];

  public:
	int TakeDamage( entvars_t *pevInflictor, entvars_t *pevAttacker, float flDamage, int bitsDamageType );
	void Setup( edict_t *pThrower, int iType, int iGen, float flDie );
	static int CountAlive( edict_t *pThrower, int iType );

  private:
	BOOL IsRunner( void ) { return m_iType == SNARK_KAMIKAZE || m_iType == SNARK_CHAIN; }
	BOOL IsPrey( CBaseEntity *pTarget );
	CBaseEntity *FindPrey( float flRange, BOOL bPlayersOnly, BOOL bNeedSight );
	CBaseEntity *HuntTarget( void );
	void ShootBolt( void );
	void RunThink( void );
	void Split( void );
	void SpawnChildren( void );

	int m_iType;
	int m_iGen;
	BOOL m_bSplit;
	BOOL m_bBlow;
	float m_flArm;
	float m_flLeap;
	float m_flNextShot;
	float m_flCheck;
	float m_flDetour;
	float m_flDetourYaw;
	Vector m_posCheck;

	static float m_flNextBounceSoundTime;

	float m_flDie;
	Vector m_vecTarget;
	float m_flNextHunt;
	float m_flNextHit;
	Vector m_posPrev;
	EHANDLE m_hOwner;
	int m_iMyClass;
};

void Snark_RemoveAll( edict_t *pThrower );

#endif
