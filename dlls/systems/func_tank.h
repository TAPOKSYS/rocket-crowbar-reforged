#ifndef FUNC_TANK_H
#define FUNC_TANK_H

#define SF_TANK_ACTIVE 0x0001
#define SF_TANK_PLAYER 0x0002
#define SF_TANK_HUMANS 0x0004
#define SF_TANK_ALIENS 0x0008
#define SF_TANK_LINEOFSIGHT 0x0010
#define SF_TANK_CANCONTROL 0x0020
#define SF_TANK_SOUNDON 0x8000

enum TANKBULLET
{
	TANK_BULLET_NONE = 0,
	TANK_BULLET_9MM  = 1,
	TANK_BULLET_MP5  = 2,
	TANK_BULLET_12MM = 3,
};

extern Vector gTankSpread[];
#define MAX_FIRING_SPREADS 5

class CFuncTank : public CBaseEntity
{
  public:
	void Spawn( void );
	void Precache( void );
	void KeyValue( KeyValueData *pkvd );
	void Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );
	void Think( void );
	void TrackTarget( void );

	virtual void Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker );
	virtual Vector UpdateTargetPosition( CBaseEntity *pTarget )
	{
		return pTarget->BodyTarget( pev->origin );
	}

	void StartRotSound( void );
	void StopRotSound( void );

	virtual int ObjectCaps( void ) { return CBaseEntity ::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }

	inline BOOL IsActive( void ) { return ( pev->spawnflags & SF_TANK_ACTIVE ) ? TRUE : FALSE; }
	inline void TankActivate( void )
	{
		pev->spawnflags |= SF_TANK_ACTIVE;
		pev->nextthink = pev->ltime + 0.1;
		m_fireLast     = 0;
	}
	inline void TankDeactivate( void )
	{
		pev->spawnflags &= ~SF_TANK_ACTIVE;
		m_fireLast = 0;
		StopRotSound();
	}
	inline BOOL CanFire( void ) { return ( gpGlobals->time - m_lastSightTime ) < m_persist; }
	BOOL InRange( float range );

	edict_t *FindTarget( edict_t *pPlayer );

	void TankTrace( const Vector &vecStart, const Vector &vecForward, const Vector &vecSpread, TraceResult &tr );

	Vector BarrelPosition( void )
	{
		Vector forward, right, up;
		UTIL_MakeVectorsPrivate( pev->angles, forward, right, up );
		return pev->origin + ( forward * m_barrelPos.x ) + ( right * m_barrelPos.y ) + ( up * m_barrelPos.z );
	}

	void AdjustAnglesForBarrel( Vector &angles, float distance );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	BOOL OnControls( entvars_t *pevTest );
	BOOL StartControl( CBasePlayer *pController );
	void StopControl( void );
	void ControllerPostFrame( void );

  protected:
	CBasePlayer *m_pController;
	float m_flNextAttack;
	Vector m_vecControllerUsePos;

	float m_yawCenter;
	float m_yawRate;
	float m_yawRange;
	float m_yawTolerance;

	float m_pitchCenter;
	float m_pitchRate;
	float m_pitchRange;
	float m_pitchTolerance;

	float m_fireLast;
	float m_fireRate;
	float m_lastSightTime;
	float m_persist;
	float m_minRange;
	float m_maxRange;

	Vector m_barrelPos;
	float m_spriteScale;
	int m_iszSpriteSmoke;
	int m_iszSpriteFlash;
	TANKBULLET m_bulletType;
	int m_iBulletDamage;

	Vector m_sightOrigin;
	int m_spread;
	int m_iszMaster;
};

class CFuncTankGun : public CFuncTank
{
  public:
	void Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker );
};

class CLaser;

class CFuncTankLaser : public CFuncTank
{
  public:
	void Activate( void );
	void KeyValue( KeyValueData *pkvd );
	void Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker );
	void Think( void );
	CLaser *GetLaser( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

  private:
	CLaser *m_pLaser;
	float m_laserTime;
};

class CFuncTankMortar : public CFuncTank
{
  public:
	void KeyValue( KeyValueData *pkvd );
	void Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker );
};

class CFuncTankRocket : public CFuncTank
{
  public:
	void Precache( void );
	void Fire( const Vector &barrelEnd, const Vector &forward, entvars_t *pevAttacker );
};

#endif
