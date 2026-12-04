#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "rcr/headshot/sv_headshot.h"

extern int gmsgHeadshot;

static CBaseEntity *s_pCollected;
static CBaseEntity *s_pDealing;

void Headshot_Precache( void )
{
	PRECACHE_SOUND( "rcr/headshot.wav" );
}

void Headshot_Clear( void )
{
	s_pCollected = NULL;
}

void Headshot_Hit( CBaseEntity *pVictim )
{
	s_pCollected = pVictim;
}

CBaseEntity *Headshot_BeginDamage( CBaseEntity *pVictim )
{
	CBaseEntity *pPrevious = s_pDealing;
	s_pDealing = s_pCollected == pVictim ? pVictim : NULL;
	if ( s_pDealing )
		s_pCollected = NULL;
	return pPrevious;
}

void Headshot_EndDamage( CBaseEntity *pPrevious )
{
	s_pDealing = pPrevious;
}

void Headshot_Death( CBaseEntity *pVictim, entvars_t *pevKiller )
{
	if ( s_pDealing != pVictim || !pevKiller || pevKiller == pVictim->pev )
		return;
	const bool bHears = ( pevKiller->flags & FL_CLIENT ) && !( pevKiller->flags & FL_FAKECLIENT );
	UTIL_LogPrintf( "Headshot: %s killed %s, sound %s\n", STRING( pevKiller->netname ), STRING( pVictim->pev->netname ), bHears ? "sent" : "not sent (killer is not a human)" );
	if ( !bHears )
		return;
	MESSAGE_BEGIN( MSG_ONE, gmsgHeadshot, NULL, pevKiller );
	MESSAGE_END();
}
