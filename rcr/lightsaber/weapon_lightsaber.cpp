#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "ai/monsters.h"
#include "weapons/weapon_base.h"
#include "core/player.h"
#ifndef CLIENT_DLL
#include "items/item_evolution.h"
#endif
#include "gameplay/gamerules.h"
#include "rcr/lightsaber/weapon_lightsaber.h"
#ifndef CLIENT_DLL
#include "rcr/lightsaber/sv_force.h"
#endif

#define SABER_DAMAGE         25.0f
#define SABER_POWER_DAMAGE   40.0f
#define SABER_CHARGE_DAMAGE  75.0f
#define SABER_FULL_DAMAGE    250.0f
#define SABER_CHARGE_MIN     0.2f
#define SABER_REFIRE         0.3f
#define SABER_POWER_REFIRE   0.25f
#define SABER_CUT_ENERGY     4
#define SABER_CHARGE_REFIRE  0.5f
#define SABER_REACH          90.0f
#define SABER_SWING_TIME     0.25f
#define SABER_HUM_PERIOD     1.85f

enum saber_anim_e
{
	SABER_IDLE = 0,
	SABER_DRAW,
	SABER_HOLSTER,
	SABER_ATTACK1HIT,
	SABER_ATTACK1MISS,
	SABER_ATTACK2MISS,
	SABER_ATTACK2HIT,
	SABER_ATTACK3MISS,
	SABER_ATTACK3HIT,
	SABER_IDLE2,
	SABER_IDLE3,
	SABER_FORCE,
	SABER_SHIELD
};
static_assert( SABER_FORCE == SABER_ANIM_FORCE, "the grip sends this one" );
static_assert( SABER_SHIELD == SABER_ANIM_CHARGE, "the client draws the charge on this one" );

LINK_ENTITY_TO_CLASS( weapon_lightsaber, CLightsaber );
#ifndef CLIENT_DLL
REGISTER_WEAPON( weapon_lightsaber, 210 );
#endif

void CLightsaber::Spawn()
{
	Precache();
	m_iId           = WEAPON_LIGHTSABER;
	m_flChargeStart = m_flNextSwing = m_flNextHum = m_flPoseBack = 0;
	m_bHandOut                                                    = FALSE;
	SET_MODEL( ENT( pev ), "models/w_saber.mdl" );
	m_iClip = -1;
	FallInit();
}

void CLightsaber::Precache( void )
{
	PRECACHE_MODEL( "models/v_saber.mdl" );
	PRECACHE_MODEL( "models/w_saber.mdl" );
	PRECACHE_MODEL( "models/p_saber.mdl" );
	static const char *const s_apszSounds[] = {
	    "rcr/saber/hit1.wav", "rcr/saber/hit2.wav", "rcr/saber/body1.wav", "rcr/saber/body2.wav",
	    "rcr/saber/swing.wav", "rcr/saber/ignite.wav", "rcr/saber/hum.wav", "rcr/saber/charge.wav",
	    "rcr/saber/breath.wav" };
	for ( const char *pszSound : s_apszSounds )
		PRECACHE_SOUND( (char *)pszSound );
#ifndef CLIENT_DLL
	Lightsaber_PrecacheForce();
#endif
}

int CLightsaber::GetItemInfo( ItemInfo *p )
{
	p->pszName   = STRING( pev->classname );
	p->pszAmmo1  = NULL;
	p->iMaxAmmo1 = -1;
	p->pszAmmo2  = NULL;
	p->iMaxAmmo2 = -1;
	p->iMaxClip  = WEAPON_NOCLIP;
	p->iSlot     = 0;
	p->iPosition = 1;
	p->iId       = WEAPON_LIGHTSABER;
	p->iWeight   = LIGHTSABER_WEIGHT;
	return 1;
}

BOOL CLightsaber::Deploy()
{
	m_flChargeStart = m_flPoseBack = m_flSwingEnd = 0;
	m_bHandOut                     = FALSE;
#ifndef CLIENT_DLL
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_ITEM, "rcr/saber/ignite.wav", 0.8, ATTN_NORM );
	m_flNextHum = gpGlobals->time + 0.8f;
#endif
	return DefaultDeploy( "models/v_saber.mdl", "models/p_saber.mdl", SABER_DRAW, "crowbar" );
}

void CLightsaber::Holster( int skiplocal  )
{
	m_flChargeStart = m_flSwingEnd = 0;
#ifndef CLIENT_DLL
	STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_STATIC, "rcr/saber/hum.wav" );
#endif
	m_pPlayer->m_flNextAttack = UTIL_WeaponTimeBase() + 0.5;
	SendWeaponAnim( SABER_HOLSTER );
}

void CLightsaber::ItemPostFrame( void )
{
#ifndef CLIENT_DLL
	const float flNow  = gpGlobals->time;
	const int iButtons = m_pPlayer->pev->button;
	const BOOL bPower  = m_pPlayer->m_bPowerUp;

	if ( flNow >= m_flNextHum )
	{
		m_flNextHum = flNow + SABER_HUM_PERIOD;
		EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_STATIC, "rcr/saber/hum.wav", 0.25, ATTN_IDLE );
	}

	if ( m_flSwingEnd > 0 )
	{
		if ( flNow > m_flSwingEnd )
			m_flSwingEnd = 0;
		else
		{
			PowerUpAttack attack( this );
			Sweep();
		}
	}

	const BOOL bHand = bPower && ( iButtons & IN_ATTACK2 );
	if ( bHand != m_bHandOut )
	{
		m_bHandOut = bHand;
		if ( bHand )
			SendWeaponAnim( SABER_FORCE );
		else if ( m_flPoseBack <= 0 || flNow >= m_flPoseBack )
			SendWeaponAnim( SABER_IDLE );
		m_flPoseBack = 0;
	}

	if ( bPower )
	{
		m_flChargeStart = 0;
		if ( bHand )
			Lightsaber_Grip( m_pPlayer );
		if ( ( iButtons & IN_ATTACK ) && flNow >= m_flNextSwing )
		{
			m_flNextSwing = flNow + SABER_POWER_REFIRE;
			PowerUpAttack attack( m_pPlayer, SABER_CUT_ENERGY );
			Cut( SABER_POWER_DAMAGE, TRUE, TRUE, "lightsaber_power" );
			m_flPoseBack = bHand ? flNow + SABER_POWER_REFIRE + 0.05f : 0;
		}
		if ( m_flPoseBack > 0 && flNow >= m_flPoseBack )
		{
			m_flPoseBack = 0;
			SendWeaponAnim( SABER_FORCE );
		}
		return;
	}

	if ( iButtons & IN_ATTACK2 )
	{
		if ( m_flChargeStart <= 0 && flNow >= m_flNextSwing )
		{
			m_flChargeStart = flNow;
			SendWeaponAnim( SABER_SHIELD );
			EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_VOICE, "rcr/saber/charge.wav", 0.7, ATTN_NORM );
		}
		return;
	}

	if ( m_flChargeStart > 0 )
	{
		const float flHeld = flNow - m_flChargeStart;
		m_flChargeStart    = 0;
		m_flNextSwing      = flNow + SABER_CHARGE_REFIRE;
		STOP_SOUND( ENT( m_pPlayer->pev ), CHAN_VOICE, "rcr/saber/charge.wav" );
		if ( flHeld >= SABER_CHARGE_TIME )
			Cut( SABER_FULL_DAMAGE, TRUE, TRUE, "lightsaber_charge" );
		else if ( flHeld >= SABER_CHARGE_MIN )
			Cut( SABER_DAMAGE + ( SABER_CHARGE_DAMAGE - SABER_DAMAGE ) * ( flHeld / SABER_CHARGE_TIME ), FALSE, FALSE, "lightsaber_charge" );
		else
			Cut( SABER_DAMAGE, FALSE, FALSE, NULL );
		return;
	}

	if ( ( iButtons & IN_ATTACK ) && flNow >= m_flNextSwing )
	{
		m_flNextSwing = flNow + SABER_REFIRE;
		Cut( SABER_DAMAGE, FALSE, FALSE, NULL );
	}
#endif
}

BOOL CLightsaber::Cut( float flDamage, BOOL bPierce, BOOL bGib, const char *pszKillName )
{
	BOOL bHit = FALSE;
#ifndef CLIENT_DLL
	PowerUp_TrackAttack( this );
	m_flSwingDamage = flDamage;
	m_bSwingPierce  = bPierce;
	m_bSwingGib     = bGib;
	m_pszSwingKill  = pszKillName;
	m_flSwingEnd    = gpGlobals->time + SABER_SWING_TIME;
	m_iSwingHits    = 0;

	m_pPlayer->SetAnimation( PLAYER_ATTACK1 );
	const int iSwing = m_iSwing++ % 3;

	bHit = Sweep();

	UTIL_MakeVectors( m_pPlayer->pev->v_angle );
	const Vector vecSrc = m_pPlayer->GetGunPosition();
	const Vector vecEnd = vecSrc + gpGlobals->v_forward * SABER_REACH;
	TraceResult tr;
	UTIL_TraceLine( vecSrc, vecEnd, dont_ignore_monsters, ENT( m_pPlayer->pev ), &tr );
	if ( tr.flFraction >= 1.0 )
		UTIL_TraceHull( vecSrc, vecEnd, dont_ignore_monsters, head_hull, ENT( m_pPlayer->pev ), &tr );
	CBaseEntity *pAimed = tr.flFraction < 1.0 ? CBaseEntity::Instance( tr.pHit ) : NULL;
	if ( pAimed && !WasHit( pAimed ) && !( bHit && pAimed->pev->takedamage == DAMAGE_NO ) )
	{
		Touch( pAimed, tr.vecEndPos );
		bHit = TRUE;
	}

	static const int s_aiMiss[3] = { SABER_ATTACK1MISS, SABER_ATTACK2MISS, SABER_ATTACK3MISS };
	static const int s_aiHit[3]  = { SABER_ATTACK1HIT, SABER_ATTACK2HIT, SABER_ATTACK3HIT };
	SendWeaponAnim( bHit ? s_aiHit[iSwing] : s_aiMiss[iSwing] );
	if ( !bHit )
		EMIT_SOUND_DYN( ENT( m_pPlayer->pev ), CHAN_WEAPON, "rcr/saber/swing.wav", 1, ATTN_NORM, 0, 96 + RANDOM_LONG( 0, 8 ) );
#endif
	return bHit;
}

BOOL CLightsaber::Sweep( void )
{
	BOOL bHit = FALSE;
#ifndef CLIENT_DLL
	CBaseEntity *pEntity = NULL;
	while ( ( pEntity = UTIL_FindEntityInSphere( pEntity, m_pPlayer->GetGunPosition(), SABER_REACH + 64.0f ) ) != NULL )
	{
		if ( WasHit( pEntity ) || !Lightsaber_InArc( m_pPlayer, pEntity, SABER_REACH ) )
			continue;
		Touch( pEntity, pEntity->Center() );
		bHit = TRUE;
	}
#endif
	return bHit;
}

BOOL CLightsaber::WasHit( CBaseEntity *pEntity )
{
#ifndef CLIENT_DLL
	for ( int i = 0; i < m_iSwingHits; i++ )
	{
		if ( (CBaseEntity *)m_ahSwingHit[i] == pEntity )
			return TRUE;
	}
	return m_iSwingHits >= SABER_SWING_VICTIMS;
#else
	return FALSE;
#endif
}

void CLightsaber::Touch( CBaseEntity *pHit, const Vector &vecAt )
{
#ifndef CLIENT_DLL
	const BOOL bBody = pHit->Classify() != CLASS_NONE && pHit->Classify() != CLASS_MACHINE;
	EMIT_SOUND( ENT( m_pPlayer->pev ), CHAN_WEAPON,
	            bBody ? ( RANDOM_LONG( 0, 1 ) ? "rcr/saber/body1.wav" : "rcr/saber/body2.wav" )
	                  : ( RANDOM_LONG( 0, 1 ) ? "rcr/saber/hit1.wav" : "rcr/saber/hit2.wav" ),
	            1, ATTN_NORM );
	if ( !bBody )
		UTIL_Sparks( vecAt );

	if ( pHit->pev->takedamage == DAMAGE_NO )
		return;
	m_ahSwingHit[m_iSwingHits++] = pHit;
	if ( bBody && pHit->IsAlive() && pHit->BloodColor() != DONT_BLEED )
		SpawnBlood( vecAt, pHit->BloodColor(), m_flSwingDamage );
	Lightsaber_Hurt( pHit, m_pPlayer, m_flSwingDamage, DMG_CLUB | ( m_bSwingGib ? DMG_ALWAYSGIB : DMG_NEVERGIB ), m_bSwingPierce, m_pszSwingKill );
#endif
}
