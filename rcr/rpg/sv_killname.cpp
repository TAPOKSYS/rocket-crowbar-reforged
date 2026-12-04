#include <string.h>
#include <stddef.h>

const char *Rpg_KillName( const char *pszClass )
{
	static const char *const s_sz[][2] = {
	    { "rpg_mine_sci", "rpg_sci" },
	    { "rpg_mine_turret", "rpg_turret" },
	    { "rpg_mine_sphere", "rpg_sphere" },
	    { "rpg_mine_candle", "rpg_candle" },
	    { "rpg_rm_rocket", "rpg_candle" },
	};
	for ( size_t i = 0; i < sizeof( s_sz ) / sizeof( s_sz[0] ); i++ )
	{
		if ( !strcmp( pszClass, s_sz[i][0] ) )
			return s_sz[i][1];
	}
	return NULL;
}
