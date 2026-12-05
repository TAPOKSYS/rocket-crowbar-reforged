




/*
*    This file is part of RCBot.
*
*    RCBot by Paul Murphy adapted from botman's template 3.
*
*    RCBot is free software; you can redistribute it and/or modify it
*    under the terms of the GNU General Public License as published by the
*    Free Software Foundation; either version 2 of the License, or (at
*    your option) any later version.
*
*    RCBot is distributed in the hope that it will be useful, but
*    WITHOUT ANY WARRANTY; without even the implied warranty of
*    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
*    General Public License for more details.
*
*    You should have received a copy of the GNU General Public License
*    along with RCBot; if not, write to the Free Software Foundation,
*    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*
*    In addition, as a special exception, the author gives permission to
*    link the code of this program with the Half-Life Game Engine ("HL
*    Engine") and Modified Game Libraries ("MODs") developed by Valve,
*    L.L.C ("Valve").  You must obey the GNU General Public License in all
*    respects for all of the code used other than the HL Engine and MODs
*    from Valve.  If you modify this file, you may extend this exception
*    to your version of the file, but you are not obligated to do so.  If
*    you do not wish to do so, delete this exception statement from your
*    version.
*
*/
/***
*
* Copyright (c) 1999, 2000 Valve LLC. All rights reserved.
*
* This product contains software technology licensed from Id
* Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
* All Rights Reserved.
*
*   This source code contains proprietary and confidential information of
*   Valve LLC and its suppliers.  Access to this code is restricted to
*   persons who have executed a written SDK license with Valve.  Any access,
*   use or distribution of this code by or to any unlicensed person is illegal.
*
****/

























































































































































































































































































































































































































































































































































































































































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
#ifndef BASEMONSTER_H
#define BASEMONSTER_H

class CBaseMonster : public CBaseToggle
{
public:
	Activity			m_Activity;
	Activity			m_IdealActivity;
	int					m_LastHitGroup;
	int					m_bitsDamageType;
	BYTE				m_rgbTimeBasedDamage[CDMG_TIMEBASED];
	MONSTERSTATE		m_MonsterState;
	MONSTERSTATE		m_IdealMonsterState;
	int					m_afConditions;
	int					m_afMemory;
	float				m_flNextAttack;
	EHANDLE				m_hEnemy;
	EHANDLE				m_hTargetEnt;
	float				m_flFieldOfView;
	int					m_bloodColor;
	Vector				m_HackedGunPos;
	Vector				m_vecEnemyLKP;

	void KeyValue(KeyValueData* pkvd) override;

	void MakeIdealYaw(Vector vecTarget);
	virtual float ChangeYaw(int speed);
	virtual bool HasHumanGibs();
	virtual bool HasAlienGibs();
	virtual void FadeMonster();
	virtual void GibMonster();
	virtual Activity GetDeathActivity();
	Activity GetSmallFlinchActivity();
	virtual void BecomeDead();
	bool		 ShouldGibMonster(int iGib);
	void		 CallGibMonster();
	virtual bool	ShouldFadeOnDeath();
	bool FCheckAITrigger();
	virtual int IRelationship(CBaseEntity* pTarget);
	int TakeHealth(float flHealth, int bitsDamageType) override;
	int TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType) override;
	int			DeadTakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType);
	float DamageForce(float damage);
	void Killed(entvars_t* pevAttacker, int iGib) override;
	virtual void PainSound() { return; }

	void RadiusDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType);
	void RadiusDamage(Vector vecSrc, entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int iClassIgnore, int bitsDamageType);

	void	SetConditions(const int iConditions) { m_afConditions |= iConditions; }
	void	ClearConditions(const int iConditions) { m_afConditions &= ~iConditions; }

	bool HasConditions(const int iConditions) const
	{
		if (m_afConditions & iConditions) return true; return false;
	}
	bool HasAllConditions(const int iConditions) const
	{
		if ((m_afConditions & iConditions) == iConditions) return true; return false;
	}

	void	Remember(const int iMemory) { m_afMemory |= iMemory; }
	void	Forget(const int iMemory) { m_afMemory &= ~iMemory; }

	bool HasMemory(const int iMemory) const
	{
		if (m_afMemory & iMemory) return true; return false;
	}
	bool HasAllMemories(const int iMemory) const
	{
		if ((m_afMemory & iMemory) == iMemory) return true; return false;
	}

	void StopAnimation() const { pev->framerate = 0; }

	virtual void ReportAIState();
	virtual void MonsterInitDead();
	void EXPORT CorpseFallThink();

	virtual void Look(int iDistance);
	virtual CBaseEntity* BestVisibleEnemy();
	CBaseEntity* CheckTraceHullAttack(float flDist, int iDamage, int iDmgType);
	virtual bool FInViewCone(CBaseEntity* pEntity);
	virtual bool FInViewCone(Vector* pOrigin);
	void TraceAttack(entvars_t* pevAttacker, float flDamage, Vector vecDir, TraceResult* ptr, int bitsDamageType) override;
	void MakeDamageBloodDecal(int cCount, float flNoise, TraceResult* ptr, const Vector& vecDir);
	bool IsAlive() override { return pev->deadflag != DEAD_DEAD; }
};

#endif