#include <string.h>
#include <stddef.h>

const char *Tripmine_KillName( const char *pszClass )
{
	static const char *const s_sz[][2] = {
	    { "bouncy_tripmine", "tripmine" },
	    { "punch_tripmine", "tripmine" },
	    { "target_tripmine", "tripmine" },
	};
	for ( size_t i = 0; i < sizeof( s_sz ) / sizeof( s_sz[0] ); i++ )
	{
		if ( !strcmp( pszClass, s_sz[i][0] ) )
			return s_sz[i][1];
	}
	return NULL;
}
