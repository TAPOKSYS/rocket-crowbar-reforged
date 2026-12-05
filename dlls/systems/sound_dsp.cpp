#include "sound_local.h"

class CEnvSound : public CPointEntity
{
  public:
	void KeyValue( KeyValueData *pkvd );
	void Spawn( void );

	void Think( void );

	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	float m_flRadius;
	float m_flRoomtype;
};

LINK_ENTITY_TO_CLASS( env_sound, CEnvSound );
TYPEDESCRIPTION CEnvSound::m_SaveData[] =
    {
        DEFINE_FIELD( CEnvSound, m_flRadius, FIELD_FLOAT ),
        DEFINE_FIELD( CEnvSound, m_flRoomtype, FIELD_FLOAT ),
};

IMPLEMENT_SAVERESTORE( CEnvSound, CBaseEntity );

void CEnvSound ::KeyValue( KeyValueData *pkvd )
{

	if ( FStrEq( pkvd->szKeyName, "radius" ) )
	{
		m_flRadius     = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	if ( FStrEq( pkvd->szKeyName, "roomtype" ) )
	{
		m_flRoomtype   = atof( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
}


BOOL FEnvSoundInRange( entvars_t *pev, entvars_t *pevTarget, float *pflRange )
{
	CEnvSound *pSound = GetClassPtr( (CEnvSound *)pev );
	Vector vecSpot1   = pev->origin + pev->view_ofs;
	Vector vecSpot2   = pevTarget->origin + pevTarget->view_ofs;
	Vector vecRange;
	float flRange;
	TraceResult tr;

	UTIL_TraceLine( vecSpot1, vecSpot2, ignore_monsters, ENT( pev ), &tr );


	if ( ( tr.fInOpen && tr.fInWater ) || tr.flFraction != 1 )
		return FALSE;


	vecRange = tr.vecEndPos - vecSpot1;
	flRange  = vecRange.Length();

	if ( pSound->m_flRadius < flRange )
		return FALSE;

	if ( pflRange )
		*pflRange = flRange;

	return TRUE;
}



void CEnvSound ::Think( void )
{

	edict_t *pentPlayer  = FIND_CLIENT_IN_PVS( edict() );
	CBasePlayer *pPlayer = NULL;

	if ( FNullEnt( pentPlayer ) )
		goto env_sound_Think_slow;

	pPlayer = GetClassPtr( (CBasePlayer *)VARS( pentPlayer ) );
	float flRange;


	if ( !FNullEnt( pPlayer->m_pentSndLast ) && ( pPlayer->m_pentSndLast == ENT( pev ) ) )
	{


		if ( pPlayer->m_flSndRoomtype != 0 && pPlayer->m_flSndRange != 0 )
		{


			if ( FEnvSoundInRange( pev, VARS( pentPlayer ), &flRange ) )
			{
				pPlayer->m_flSndRange = flRange;
				goto env_sound_Think_fast;
			}
			else
			{


				pPlayer->m_flSndRange    = 0;
				pPlayer->m_flSndRoomtype = 0;
				goto env_sound_Think_slow;
			}
		}
		else
		{
			goto env_sound_Think_slow;
		}
	}


	if ( FEnvSoundInRange( pev, VARS( pentPlayer ), &flRange ) )
	{
		if ( flRange < pPlayer->m_flSndRange || pPlayer->m_flSndRange == 0 )
		{
			pPlayer->m_pentSndLast   = ENT( pev );
			pPlayer->m_flSndRoomtype = m_flRoomtype;
			pPlayer->m_flSndRange    = flRange;



			MESSAGE_BEGIN( MSG_ONE, SVC_ROOMTYPE, NULL, pentPlayer );
			WRITE_SHORT( (short)m_flRoomtype );
			MESSAGE_END();

		}
	}


env_sound_Think_fast:
	pev->nextthink = gpGlobals->time + 0.25;
	return;

env_sound_Think_slow:
	pev->nextthink = gpGlobals->time + 0.75;
	return;
}

void CEnvSound ::Spawn()
{
	pev->nextthink = gpGlobals->time + RANDOM_FLOAT( 0.0, 0.5 );
}
