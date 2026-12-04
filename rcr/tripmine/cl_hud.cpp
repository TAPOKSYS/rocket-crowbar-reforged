#include "hud.h"
#include "cl_util.h"
#include "hud/weapon_hud.h"
#include <stdio.h>

static HSPRITE s_left[2];
static void LoadBadges( const char *dir )
{
    s_left[0] = s_left[1] = 0;
    if ( !dir ) dir = ScreenWidth >= 640 ? "640" : "320";
    char path[128];
    for ( int i = 0; i < 2; ++i )
    {
        snprintf( path, sizeof(path), "sprites/%s/hud_tripmine_mode%d.spr", dir, i * 2 );
        s_left[i] = SPR_Load( path );
    }
}
static int Badge( bool power ) { return s_left[power ? 1 : 0]; }
static WeaponHud s_hud( "weapon_tripmine", NULL, NULL, NULL, NULL, LoadBadges, Badge, "hud_tripmine_mode1", "hud_tripmine_mode3", "hud_tripmine_lr" );
