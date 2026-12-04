#pragma once

extern int g_iSgSmokeSprite;
extern int g_iSgWoodGibs;

inline void SG_RandomHead( entvars_t *pev )
{
	pev->body = RANDOM_LONG( 0, 3 );
	pev->skin = pev->body == 2 ? 1 : 0;
}

class CShotgunSci : public CGrenade
{
  public:
	void Spawn( void );
	void EXPORT FlyThink( void );
	void EXPORT HitTouch( CBaseEntity *pOther );
	void Aim( void );

	char m_szScream[32];
};

class CShotgunHEV : public CGrenade
{
  public:
	void Spawn( void );
	void EXPORT EngineThink( void );
	void EXPORT HitTouch( CBaseEntity *pOther );

	float m_flEngineEnd;
	float m_flLastThink;
};

class CShotgunRunner : public CGrenade
{
  public:
	void Spawn( void );
	void EXPORT RunThink( void );
	void EXPORT HitTouch( CBaseEntity *pOther );
	void Killed( entvars_t *pevAttacker, int iGib );
	void EXPORT ShotThink( void ) { Burst(); }
	BOOL IsTarget( CBaseEntity *pEntity );
	CBaseEntity *FindTarget( void );
	BOOL TryStep( float flYaw, float flDist );
	void Burst( void );

	EHANDLE m_hShooter;
	EHANDLE m_hTarget;
	float m_flDieTime;
	float m_flNextLook;
	float m_flNextHop;
	float m_flPushEnd;
	BOOL m_bDiving;
	void Stand( void );
	Vector m_vecPush;
	void Jump( Vector vecForward, float flSpeed, float flUp );
	float m_flStuckCheck;
	Vector m_vecStuckOrigin;
	char m_szScream[32];
};

class CShotgunCrate : public CBaseEntity
{
  public:
	void Spawn( void );
	void EXPORT HitTouch( CBaseEntity *pOther ) { Burst(); }
	void EXPORT DieThink( void ) { Burst(); }
	void Burst( void );

	EHANDLE m_hShooter;
	float m_flWeaken;
};
