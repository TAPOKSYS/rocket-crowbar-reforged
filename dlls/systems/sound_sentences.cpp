#include "sound_local.h"


#define CSENTENCE_LRU_MAX 32


typedef struct sentenceg
{
	char szgroupname[CBSENTENCENAME_MAX];
	int count;
	unsigned char rgblru[CSENTENCE_LRU_MAX];

} SENTENCEG;

#define CSENTENCEG_MAX 200

SENTENCEG rgsentenceg[CSENTENCEG_MAX];
int fSentencesInit = FALSE;

char gszallsentencenames[CVOXFILESENTENCEMAX][CBSENTENCENAME_MAX];
int gcallsentences = 0;


void USENTENCEG_InitLRU( unsigned char *plru, int count )
{
	int i, j, k;
	unsigned char swapVal;

	if ( !fSentencesInit )
		return;

	if ( count > CSENTENCE_LRU_MAX )
		count = CSENTENCE_LRU_MAX;

	for ( i = 0; i < count; i++ )
		plru[i] = (unsigned char)i;

	for ( i = 0; i < ( count * 4 ); i++ )
	{
		j       = RANDOM_LONG( 0, count - 1 );
		k       = RANDOM_LONG( 0, count - 1 );
		swapVal = plru[j];
		plru[j] = plru[k];
		plru[k] = swapVal;
	}
}


int USENTENCEG_PickSequential( int isentenceg, char *szfound, int ipick, int freset )
{
	char *szgroupname;
	unsigned char count;
	char sznum[8];

	if ( !fSentencesInit )
		return -1;

	if ( isentenceg < 0 || isentenceg >= CSENTENCEG_MAX )
		return -1;

	szgroupname = rgsentenceg[isentenceg].szgroupname;
	count       = rgsentenceg[isentenceg].count;

	if ( count == 0 )
		return -1;

	if ( ipick >= count )
		ipick = count - 1;

	snprintf( sznum, sizeof( sznum ), "%d", ipick );
	snprintf( szfound, 64, "!%s%s", szgroupname, sznum );

	if ( ipick >= count )
	{
		if ( freset )
			return 0;
		else
			return count;
	}

	return ipick + 1;
}


int USENTENCEG_Pick( int isentenceg, char *szfound )
{
	char *szgroupname;
	unsigned char *plru;
	unsigned char i;
	unsigned char count;
	char sznum[8];
	unsigned char ipick;
	int ffound = FALSE;

	if ( !fSentencesInit )
		return -1;

	if ( isentenceg < 0 || isentenceg >= CSENTENCEG_MAX )
		return -1;

	szgroupname = rgsentenceg[isentenceg].szgroupname;
	count       = rgsentenceg[isentenceg].count;
	plru        = rgsentenceg[isentenceg].rgblru;

	while ( !ffound )
	{
		for ( i = 0; i < count; i++ )
			if ( plru[i] != 0xFF )
			{
				ipick   = plru[i];
				plru[i] = 0xFF;
				ffound  = TRUE;
				break;
			}

		if ( !ffound )
			USENTENCEG_InitLRU( plru, count );
		else
		{
			snprintf( sznum, sizeof( sznum ), "%d", ipick );
			snprintf( szfound, 64, "!%s%s", szgroupname, sznum );
			return ipick;
		}
	}
	return -1;
}



int SENTENCEG_GetIndex( const char *szgroupname )
{
	int i;

	if ( !fSentencesInit || !szgroupname )
		return -1;


	i = 0;
	while ( i < CSENTENCEG_MAX && rgsentenceg[i].count )
	{
		if ( !strcmp( szgroupname, rgsentenceg[i].szgroupname ) )
			return i;
		i++;
	}

	return -1;
}


int SENTENCEG_PlayRndI( edict_t *entity, int isentenceg,
                        float volume, float attenuation, int flags, int pitch )
{
	char name[64];
	int ipick;

	if ( !fSentencesInit )
		return -1;

	if ( isentenceg < 0 || isentenceg >= CSENTENCEG_MAX )
		return -1;

	name[0] = 0;

	ipick = USENTENCEG_Pick( isentenceg, name );
	if ( ipick >= 0 && name[0] )
		EMIT_SOUND_DYN( entity, CHAN_VOICE, name, volume, attenuation, flags, pitch );
	return ipick;
}


int SENTENCEG_PlayRndSz( edict_t *entity, const char *szgroupname,
                         float volume, float attenuation, int flags, int pitch )
{
	char name[64];
	int ipick;
	int isentenceg;

	if ( !fSentencesInit )
		return -1;

	name[0] = 0;

	isentenceg = SENTENCEG_GetIndex( szgroupname );
	if ( isentenceg < 0 )
	{
		ALERT( at_console, "No such sentence group %s\n", szgroupname );
		return -1;
	}

	ipick = USENTENCEG_Pick( isentenceg, name );
	if ( ipick >= 0 && name[0] )
		EMIT_SOUND_DYN( entity, CHAN_VOICE, name, volume, attenuation, flags, pitch );

	return ipick;
}


int SENTENCEG_PlaySequentialSz( edict_t *entity, const char *szgroupname,
                                float volume, float attenuation, int flags, int pitch, int ipick, int freset )
{
	char name[64];
	int ipicknext;
	int isentenceg;

	if ( !fSentencesInit )
		return -1;

	name[0] = 0;

	isentenceg = SENTENCEG_GetIndex( szgroupname );
	if ( isentenceg < 0 )
		return -1;

	ipicknext = USENTENCEG_PickSequential( isentenceg, name, ipick, freset );
	if ( ipicknext >= 0 && name[0] )
		EMIT_SOUND_DYN( entity, CHAN_VOICE, name, volume, attenuation, flags, pitch );
	return ipicknext;
}


void SENTENCEG_Stop( edict_t *entity, int isentenceg, int ipick )
{
	char buffer[64];
	char sznum[8];

	if ( !fSentencesInit )
		return;

	if ( isentenceg < 0 || isentenceg >= CSENTENCEG_MAX || ipick < 0 )
		return;

	snprintf( sznum, sizeof( sznum ), "%d", ipick );
	snprintf( buffer, sizeof( buffer ), "!%s%s", rgsentenceg[isentenceg].szgroupname, sznum );

	STOP_SOUND( entity, CHAN_VOICE, buffer );
}


void SENTENCEG_Init()
{
	char buffer[512];
	char szgroup[64];
	int i, j;
	int isentencegs;

	if ( fSentencesInit )
		return;

	memset( gszallsentencenames, 0, CVOXFILESENTENCEMAX * CBSENTENCENAME_MAX );
	gcallsentences = 0;

	memset( rgsentenceg, 0, CSENTENCEG_MAX * sizeof( SENTENCEG ) );
	memset( buffer, 0, 512 );
	memset( szgroup, 0, 64 );
	isentencegs = -1;

	int filePos    = 0, fileSize;
	byte *pMemFile = g_engfuncs.pfnLoadFileForMe( "sound/sentences.txt", &fileSize );
	if ( !pMemFile )
		return;

	while ( memfgets( pMemFile, fileSize, filePos, buffer, 511 ) != NULL )
	{
		i = 0;
		while ( buffer[i] && buffer[i] == ' ' )
			i++;

		if ( !buffer[i] )
			continue;

		if ( buffer[i] == '/' || !isalpha( buffer[i] ) )
			continue;

		j = i;
		while ( buffer[j] && buffer[j] != ' ' )
			j++;

		if ( !buffer[j] )
			continue;

		if ( gcallsentences >= CVOXFILESENTENCEMAX )
		{
			ALERT( at_error, "Too many sentences in sentences.txt!\n" );
			break;
		}

		buffer[j]           = 0;
		const char *pString = buffer + i;

		if ( strlen( pString) >= CBSENTENCENAME_MAX )
			ALERT( at_warning, "Sentence %s longer than %d letters\n", pString, CBSENTENCENAME_MAX - 1 );

		strncpy( gszallsentencenames[gcallsentences], pString, CBSENTENCENAME_MAX - 1 );
		gszallsentencenames[gcallsentences][CBSENTENCENAME_MAX - 1] = '\0';
		gcallsentences++;

		j--;
		if ( j <= i )
			continue;
		if ( !isdigit( buffer[j] ) )
			continue;

		while ( j > i && isdigit( buffer[j] ) )
			j--;

		if ( j <= i )
			continue;

		buffer[j + 1] = 0;


		if ( strcmp( szgroup, &( buffer[i] ) ) )
		{
			isentencegs++;
			if ( isentencegs >= CSENTENCEG_MAX )
			{
				ALERT( at_error, "Too many sentence groups in sentences.txt!\n" );
				break;
			}

			strncpy( rgsentenceg[isentencegs].szgroupname, &( buffer[i] ), sizeof( rgsentenceg[isentencegs].szgroupname ) - 1 );
			rgsentenceg[isentencegs].szgroupname[sizeof( rgsentenceg[isentencegs].szgroupname ) - 1] = '\0';
			rgsentenceg[isentencegs].count = 1;

			strncpy( szgroup, &( buffer[i] ), sizeof( szgroup ) - 1 );
			szgroup[sizeof( szgroup ) - 1] = '\0';

			continue;
		}
		else
		{
			if ( isentencegs >= 0 && isentencegs < CSENTENCEG_MAX )
				rgsentenceg[isentencegs].count++;
		}
	}

	g_engfuncs.pfnFreeFile( pMemFile );

	fSentencesInit = TRUE;


	i = 0;

	while ( i < CSENTENCEG_MAX && rgsentenceg[i].count )
	{
		USENTENCEG_InitLRU( &( rgsentenceg[i].rgblru[0] ), rgsentenceg[i].count );
		i++;
	}
}


int SENTENCEG_Lookup( const char *sample, char *sentencenum )
{
	char sznum[8];

	int i;
	for ( i = 0; i < gcallsentences; i++ )
		if ( !stricmp( gszallsentencenames[i], sample + 1 ) )
		{
			if ( sentencenum )
			{
				snprintf( sznum, sizeof( sznum ), "%d", i );
				snprintf( sentencenum, CBSENTENCENAME_MAX, "!%s", sznum );
			}
			return i;
		}
	return -1;
}

void EMIT_SOUND_SUIT( edict_t *entity, const char *sample )
{
	float fvol;
	int pitch = PITCH_NORM;

	fvol = CVAR_GET_FLOAT( "suitvolume" );
	if ( RANDOM_LONG( 0, 1 ) )
		pitch = RANDOM_LONG( 0, 6 ) + 98;

	if ( fvol > 0.05 )
		EMIT_SOUND_DYN( entity, CHAN_STATIC, sample, fvol, ATTN_NORM, 0, pitch );
}


void EMIT_GROUPID_SUIT( edict_t *entity, int isentenceg )
{
	float fvol;
	int pitch = PITCH_NORM;

	if ( isentenceg < 0 || isentenceg >= CSENTENCEG_MAX )
		return;

	fvol = CVAR_GET_FLOAT( "suitvolume" );
	if ( RANDOM_LONG( 0, 1 ) )
		pitch = RANDOM_LONG( 0, 6 ) + 98;

	if ( fvol > 0.05 )
		SENTENCEG_PlayRndI( entity, isentenceg, fvol, ATTN_NORM, 0, pitch );
}


void EMIT_GROUPNAME_SUIT( edict_t *entity, const char *groupname )
{
	float fvol;
	int pitch = PITCH_NORM;

	fvol = CVAR_GET_FLOAT( "suitvolume" );
	if ( RANDOM_LONG( 0, 1 ) )
		pitch = RANDOM_LONG( 0, 6 ) + 98;

	if ( fvol > 0.05 )
		SENTENCEG_PlayRndSz( entity, groupname, fvol, ATTN_NORM, 0, pitch );
}

