#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "core/player.h"
#include "weapons/weapon_base.h"
#include "gameplay/gamerules.h"
#include "rcr/satchel/sv_cult.h"
#include "rcr/difficulty/sv_difficulty.h"
#include "rcr/difficulty/difficulty.h"
#include "rcr/difficulty/ammo.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

extern int gmsgRcrDiff;

#define FREEZE_LIMIT  120.0f
#define AIM_DISTANCE  4096.0f
#define KEY_ATTEMPTS  3

enum { AIM_OFF, AIM_LIGHT, AIM_STRONG };

static cvar_t s_cvarKey = { "rcr_admin_key", "", FCVAR_PROTECTED };

static bool s_bChosen;
static int s_iAdmin[33];
static int s_iWrongUser[33];
static int s_iWrongCount[33];
static bool s_bFrozen;
static float s_flFreezeUntil;
static float s_flPrevFreeze;

static const char *const s_pszLevels[4] = { "Easy", "Medium", "Hard", "Hardcore" };

static const char *const s_pszWeapons[DIFF_WEAPONS] = {
    "crowbar", "glock", "python", "mp5", "crossbow", "shotgun", "rpg",
    "gauss", "egon", "hornetgun", "handgrenade", "satchel", "snark", "lightsaber", "sniper", "blaster",
};

static int s_iWantBots = -1;
static float s_flLastTime;
static bool s_bPutBack;
static bool s_bLoaded;
static int s_iLevel;
static int s_iShoot = -1, s_iFreeze = -1;
static int s_iWeapon[DIFF_WEAPONS];

static const char *MenuFile( void )
{
	static char path[300];
	char dir[200];
	GET_GAME_DIR( dir );
	snprintf( path, sizeof( path ), "%s/rcr_menu.txt", dir );
	return path;
}

static void SaveMenu( void )
{
	FILE *f = fopen( MenuFile(), "w" );
	if ( !f )
	{
		UTIL_LogPrintf( "rcr difficulty: cannot write %s\n", MenuFile() );
		return;
	}
	if ( s_iWantBots >= 0 )
		fprintf( f, "bots %d\n", s_iWantBots );
	if ( s_iLevel )
		fprintf( f, "level %d\n", s_iLevel );
	if ( s_iShoot >= 0 )
		fprintf( f, "shoot %d\n", s_iShoot );
	if ( s_iFreeze >= 0 )
		fprintf( f, "freeze %d\n", s_iFreeze );
	for ( int i = 0; i < DIFF_WEAPONS; i++ )
		if ( s_iWeapon[i] >= 0 )
			fprintf( f, "weapon %d %d\n", i, s_iWeapon[i] );
	fclose( f );
}

static bool LoadMenu( void )
{
	for ( int i = 0; i < DIFF_WEAPONS; i++ )
		s_iWeapon[i] = -1;
	FILE *f = fopen( MenuFile(), "r" );
	if ( !f )
		return false;
	char key[32];
	int a, b;
	while ( fscanf( f, "%31s %d", key, &a ) == 2 )
	{
		if ( !strcmp( key, "bots" ) )
			s_iWantBots = a;
		else if ( !strcmp( key, "level" ) )
			s_iLevel = a;
		else if ( !strcmp( key, "shoot" ) )
			s_iShoot = a;
		else if ( !strcmp( key, "freeze" ) )
			s_iFreeze = a;
		else if ( !strcmp( key, "weapon" ) && fscanf( f, "%d", &b ) == 1 && a >= 0 && a < DIFF_WEAPONS )
			s_iWeapon[a] = b;
	}
	fclose( f );
	return true;
}

static const char *WeaponCvar( int i );

static void ApplyMenu( void )
{
	if ( s_iWantBots >= 0 )
		CVAR_SET_FLOAT( "rcbot_bots", (float)s_iWantBots );
	if ( s_iLevel >= 1 && s_iLevel <= 4 )
		CVAR_SET_FLOAT( "rcbot_difficulty", (float)s_iLevel );
	if ( s_iShoot >= 0 )
		CVAR_SET_FLOAT( "rcbot_shoot", (float)s_iShoot );
	if ( s_iFreeze >= 0 )
		CVAR_SET_FLOAT( "rcbot_freeze", (float)s_iFreeze );
	for ( int i = 0; i < DIFF_WEAPONS; i++ )
		if ( s_iWeapon[i] >= 0 )
			CVAR_SET_FLOAT( WeaponCvar( i ), (float)s_iWeapon[i] );
}

void Difficulty_Register( void )
{
	CVAR_REGISTER( &s_cvarKey );
}

static int Level( void )
{
	const int n = (int)CVAR_GET_FLOAT( "rcbot_difficulty" );
	return n >= 1 && n <= 4 ? n : 2;
}

static int AimStrength( void )
{
	const int level = Level();
	return level == 1 ? AIM_STRONG : level == 2 ? AIM_LIGHT : AIM_OFF;
}

static bool IsAdmin( edict_t *pEntity )
{
	const int slot = ENTINDEX( pEntity );
	if ( slot < 1 || slot > 32 || ( pEntity->v.flags & FL_FAKECLIENT ) )
		return false;
	if ( !IS_DEDICATED_SERVER() )
		return slot == 1;
	return s_iAdmin[slot] != 0 && s_iAdmin[slot] == GETPLAYERUSERID( pEntity );
}

bool Difficulty_IsAdmin( edict_t *pEntity )
{
	return IsAdmin( pEntity );
}

static const char *WeaponCvar( int i )
{
	static char name[48];
	snprintf( name, sizeof( name ), "rcbot_weapon_%s", s_pszWeapons[i] );
	return name;
}

static void Send( entvars_t *pev, int action )
{
	int bits = 0;
	for ( int i = 0; i < DIFF_WEAPONS; i++ )
		if ( CVAR_GET_FLOAT( WeaponCvar( i ) ) != 0 )
			bits |= 1 << i;
	if ( CVAR_GET_FLOAT( "rcbot_shoot" ) != 0 )
		bits |= 1 << DIFF_BIT_SHOOT;
	if ( CVAR_GET_FLOAT( "rcbot_freeze" ) != 0 && !s_bFrozen )
		bits |= 1 << DIFF_BIT_FREEZE;

	MESSAGE_BEGIN( MSG_ONE, gmsgRcrDiff, NULL, pev );
	WRITE_BYTE( action );
	WRITE_BYTE( Level() );
	WRITE_BYTE( (int)CVAR_GET_FLOAT( "rcbot_bots" ) );
	WRITE_LONG( bits );
	MESSAGE_END();
}

static void Unfreeze( void )
{
	if ( !s_bFrozen )
		return;
	s_bFrozen = false;
	CVAR_SET_FLOAT( "rcbot_freeze", s_flPrevFreeze );
}

static void Open( entvars_t *pev )
{
	if ( !IS_DEDICATED_SERVER() && !s_bChosen )
	{
		if ( !s_bFrozen )
		{
			s_flPrevFreeze = CVAR_GET_FLOAT( "rcbot_freeze" );
			s_bFrozen      = true;
			CVAR_SET_FLOAT( "rcbot_freeze", 1 );
		}
		s_flFreezeUntil = gpGlobals->time + FREEZE_LIMIT;
	}
	Send( pev, DIFF_MSG_OPEN );
}

void Difficulty_Hello( entvars_t *pevPlayer )
{
	if ( pevPlayer->flags & FL_FAKECLIENT )
		return;
	Send( pevPlayer, DIFF_MSG_HELLO );
	if ( !s_bChosen && !IS_DEDICATED_SERVER() && IsAdmin( ENT( pevPlayer ) ) )
		Open( pevPlayer );
}

void Difficulty_Disconnect( edict_t *pEntity )
{
	const int slot = ENTINDEX( pEntity );
	if ( slot < 1 || slot > 32 )
		return;
	s_iAdmin[slot] = 0;
	if ( !IS_DEDICATED_SERVER() && slot == 1 )
	{
		Unfreeze();
		s_bChosen = false;
	}
}

void Difficulty_Frame( void )
{
	if ( !s_bLoaded )
	{
		s_bLoaded = true;
		s_bPutBack = LoadMenu();
	}
	if ( gpGlobals->time < s_flLastTime )
		s_bPutBack = true;
	s_flLastTime = gpGlobals->time;
	if ( s_bPutBack && gpGlobals->time > 3.0f )
	{
		s_bPutBack = false;
		ApplyMenu();
	}

	if ( s_bFrozen && ( gpGlobals->time > s_flFreezeUntil || s_flFreezeUntil > gpGlobals->time + FREEZE_LIMIT ) )
		Unfreeze();
}

static void CheckKey( edict_t *pEntity, const char *pszKey )
{
	const int slot = ENTINDEX( pEntity );
	if ( !IS_DEDICATED_SERVER() || slot < 1 || slot > 32 || !s_cvarKey.string[0] )
		return;
	const int user = GETPLAYERUSERID( pEntity );
	if ( s_iWrongUser[slot] == user && s_iWrongCount[slot] >= KEY_ATTEMPTS )
		return;
	if ( strcmp( pszKey, s_cvarKey.string ) )
	{
		if ( s_iWrongUser[slot] != user )
			s_iWrongCount[slot] = 0;
		s_iWrongUser[slot] = user;
		s_iWrongCount[slot]++;
		UTIL_LogPrintf( "rcr difficulty: wrong admin key from \"%s\"\n", STRING( pEntity->v.netname ) );
		return;
	}
	s_iAdmin[slot] = user;
	UTIL_LogPrintf( "rcr difficulty: \"%s\" is the admin\n", STRING( pEntity->v.netname ) );
	if ( !s_bChosen )
		Open( &pEntity->v );
}

static void Choose( edict_t *pEntity, int level )
{
	if ( level < 0 || level > 4 )
		return;
	s_bChosen = true;
	Unfreeze();
	if ( level == 0 )
		return;
	CVAR_SET_FLOAT( "rcbot_difficulty", (float)level );
	s_iLevel = level;
	SaveMenu();
	char text[128];
	snprintf( text, sizeof( text ), "Game difficulty: %s\n", s_pszLevels[level - 1] );
	UTIL_ClientPrintAll( HUD_PRINTTALK, text );
	UTIL_LogPrintf( "rcr difficulty: \"%s\" chose level %d\n", STRING( pEntity->v.netname ), level );
}

static void SetBots( edict_t *pEntity )
{
	const char *what = CMD_ARGV( 1 );
	if ( FStrEq( what, "weapon" ) )
	{
		const int i = atoi( CMD_ARGV( 2 ) );
		if ( CMD_ARGC() < 4 || i < 0 || i >= DIFF_WEAPONS )
			return;
		s_iWeapon[i] = atoi( CMD_ARGV( 3 ) ) ? 1 : 0;
		CVAR_SET_FLOAT( WeaponCvar( i ), (float)s_iWeapon[i] );
	}
	else if ( CMD_ARGC() < 3 )
		return;
	else if ( FStrEq( what, "count" ) )
	{
		const int most = gpGlobals->maxClients - 1;
		int n          = atoi( CMD_ARGV( 2 ) );
		n              = n < 0 ? 0 : n > most ? most : n;
		s_iWantBots    = n;
		CVAR_SET_FLOAT( "rcbot_bots", (float)n );
	}
	else if ( FStrEq( what, "shoot" ) )
	{
		s_iShoot = atoi( CMD_ARGV( 2 ) ) ? 1 : 0;
		CVAR_SET_FLOAT( "rcbot_shoot", (float)s_iShoot );
	}
	else if ( FStrEq( what, "freeze" ) )
	{
		s_bFrozen = false;
		s_iFreeze = atoi( CMD_ARGV( 2 ) ) ? 1 : 0;
		CVAR_SET_FLOAT( "rcbot_freeze", (float)s_iFreeze );
	}
	else
		return;
	SaveMenu();
	UTIL_LogPrintf( "rcr difficulty: \"%s\" set bots %s %s %s\n", STRING( pEntity->v.netname ), what,
	    CMD_ARGV( 2 ), CMD_ARGC() > 3 ? CMD_ARGV( 3 ) : "" );
	Send( &pEntity->v, DIFF_MSG_BOTS );
}

bool Difficulty_Command( edict_t *pEntity )
{
	if ( FStrEq( CMD_ARGV( 0 ), "rcr_bots" ) )
	{
		if ( CMD_ARGC() > 1 && IsAdmin( pEntity ) )
			SetBots( pEntity );
		return true;
	}
	const char *pcmd = CMD_ARGV( 0 );
	if ( FStrEq( pcmd, "rcr_adminkey" ) )
	{
		if ( CMD_ARGC() > 1 )
			CheckKey( pEntity, CMD_ARGV( 1 ) );
		return true;
	}
	if ( FStrEq( pcmd, "rcr_gamediff_ask" ) )
	{
		if ( IsAdmin( pEntity ) )
			Open( &pEntity->v );
		else
			ClientPrint( &pEntity->v, HUD_PRINTCONSOLE, "Game difficulty: only the admin may change it\n" );
		return true;
	}
	if ( FStrEq( pcmd, "rcr_gamediff" ) )
	{
		if ( CMD_ARGC() > 1 && IsAdmin( pEntity ) )
			Choose( pEntity, atoi( CMD_ARGV( 1 ) ) );
		return true;
	}
	return false;
}

static float Wrap( float angle )
{
	while ( angle > 180 )
		angle -= 360;
	while ( angle < -180 )
		angle += 360;
	return angle;
}

CAimAssist::CAimAssist( CBasePlayer *pPlayer )
    : m_pPlayer( pPlayer ), m_flPitch( 0 ), m_flYaw( 0 )
{
	entvars_t *pev = pPlayer->pev;
	if ( ( pev->flags & FL_FAKECLIENT ) || !( pev->button & ( IN_ATTACK | IN_ATTACK2 ) ) || !pPlayer->IsAlive() )
		return;
	const int strength = AimStrength();
	if ( strength == AIM_OFF || !pPlayer->m_pActiveItem )
		return;
	const char *pszWeapon = STRING( pPlayer->m_pActiveItem->pev->classname );
	if ( !strcmp( pszWeapon, "weapon_satchel" ) || !strcmp( pszWeapon, "weapon_tripmine" ) ||
	    !strcmp( pszWeapon, "weapon_snark" ) || !strcmp( pszWeapon, "weapon_handgrenade" ) )
		return;

	const float cone = strength == AIM_STRONG ? 7.0f : 3.5f;
	const float pull = strength == AIM_STRONG ? 0.9f : 0.5f;

	const Vector angles = pev->v_angle + pev->punchangle;
	UTIL_MakeVectors( angles );
	const Vector forward = gpGlobals->v_forward;
	const Vector source  = pPlayer->GetGunPosition();
	float best           = cos( cone * M_PI / 180.0 );
	Vector bestDir;
	bool found = false;

	for ( int i = 1; i <= gpGlobals->maxClients; i++ )
	{
		CBaseEntity *pOther = UTIL_PlayerByIndex( i );
		if ( !pOther || pOther == pPlayer || !pOther->IsAlive() || pOther->pev->iuser1 != 0 ||
		    pOther->pev->takedamage == DAMAGE_NO || pOther->pev->solid == SOLID_NOT || ( pOther->pev->effects & EF_NODRAW ) )
			continue;
		if ( g_pGameRules->PlayerRelationship( pPlayer, pOther ) == GR_TEAMMATE ||
		    Cult_Allied( pPlayer->edict(), pOther->edict() ) )
			continue;
		const Vector target = pOther->pev->origin + Vector( 0, 0, 8 );
		const Vector way    = target - source;
		if ( way.Length() > AIM_DISTANCE )
			continue;
		const Vector dir = way.Normalize();
		const float dot  = DotProduct( dir, forward );
		if ( dot <= best )
			continue;
		TraceResult tr;
		UTIL_TraceLine( source, target, dont_ignore_monsters, pPlayer->edict(), &tr );
		if ( tr.flFraction != 1.0f && tr.pHit != pOther->edict() )
			continue;
		best    = dot;
		bestDir = dir;
		found   = true;
	}
	if ( !found )
		return;

	const Vector wanted = UTIL_VecToAngles( bestDir );
	m_flPitch           = Wrap( -wanted.x - angles.x ) * pull;
	m_flYaw             = Wrap( wanted.y - angles.y ) * pull;
	pev->v_angle.x += m_flPitch;
	pev->v_angle.y += m_flYaw;
}

CAimAssist::~CAimAssist()
{
	m_pPlayer->pev->v_angle.x -= m_flPitch;
	m_pPlayer->pev->v_angle.y -= m_flYaw;
}

static const int s_iAmmoQuarters[4] = { 3, 4, 5, 6 };
static int s_iAmmoOwed[33];

float Difficulty_CostScale( void )
{
	return s_iAmmoQuarters[Level() - 1] / 4.0f;
}

int Difficulty_AmmoCost( CBasePlayer *pPlayer, int iAmmo )
{
	const int i      = pPlayer->entindex() % 33;
	const int iTotal = s_iAmmoOwed[i] + iAmmo * s_iAmmoQuarters[Level() - 1];
	const int iTaken = ( iTotal + 2 ) / 4;
	s_iAmmoOwed[i]   = iTotal - iTaken * 4;
	return iTaken;
}
