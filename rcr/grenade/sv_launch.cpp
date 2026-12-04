#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "rcr/grenade/sv_killname.h"

void CBasePlayer::LaunchThink( void )
{
	if ( !m_flLaunched )
		return;

	if ( pev->waterlevel >= 2 || pev->movetype != MOVETYPE_WALK )
		m_flLaunched = 0;
	else if ( !( pev->flags & FL_ONGROUND ) )
		m_bLaunchedAir = TRUE;
	else if ( m_bLaunchedAir )
	{
		m_flLaunched     = 0;
		m_flFallVelocity = 0;
		CBaseEntity *pBy = m_hLauncher;
		entvars_t *pevBy = pBy ? pBy->pev : VARS( eoNullEntity );
		EMIT_SOUND( ENT( pev ), CHAN_ITEM, "common/bodysplat.wav", 1, ATTN_NORM );
		CGrenadeKillName name( pevBy, pBy ? "grenade_launch" : NULL );
		TakeDamage( pevBy, pevBy, 100, DMG_FALL );
		pev->punchangle.x = 0;
	}
	else if ( gpGlobals->time > m_flLaunched + 0.5f )
		m_flLaunched = 0;
}
