#include "hud.h"
#include "cl_util.h"
#include "hud/hud_ammo.h"
#include "hud/weapon_hud.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "com_model.h"
#include "studio.h"
#include "r_studioint.h"
#include "rcr/hornetgun/cl_hud.h"

int HUD_HasPowerUp( void );

extern engine_studio_api_t IEngineStudio;

static int Hornetgun_ViewSkin( int  )
{
    const WEAPON *pHeld = gHUD.m_Ammo.Held();
    int n = pHeld && !strcmp( pHeld->szName, "weapon_hornetgun" ) ? gWR.CountAmmo( pHeld->iAmmoType ) : 0;
    n = n < 0 ? 0 : ( n > 20 ? 20 : n );
    return n + ( HUD_HasPowerUp() ? 21 : 0 );
}

void Hornetgun_StudioPartLight( const char *pszPart, const cl_entity_s *pEntity )
{
    if ( strcmp( pszPart, "rl_hgpwr" ) )
        return;
    float flLevel = 1.0f;
    if ( pEntity == gEngfuncs.GetViewModel() && HUD_HasPowerUp() )
        flLevel = 0.35f + 0.65f * ( 0.5f + 0.5f * cosf( fmodf( gEngfuncs.GetClientTime(), 2.0f ) * (float)M_PI ) );
    static float s_vecDown[3] = { 0.0f, 0.0f, -1.0f };
    alight_t light;
    light.ambientlight = (int)( 255.0f * flLevel );
    light.shadelight = 0;
    light.color[0] = light.color[1] = light.color[2] = 1.0f;
    light.plightvec = s_vecDown;
    IEngineStudio.StudioSetupLighting( &light );
}

static HSPRITE s_left[2];
static void LoadBadges( const char *dir )
{
    s_left[0] = s_left[1] = 0;
    if ( !dir ) dir = ScreenWidth >= 640 ? "640" : "320";
    char path[128];
    for ( int i = 0; i < 2; ++i )
    {
        snprintf( path, sizeof(path), "sprites/%s/hud_hornetgun_mode%d.spr", dir, i * 2 );
        s_left[i] = SPR_Load( path );
    }
}
static int Badge( bool power ) { return s_left[power ? 1 : 0]; }
static WeaponHud s_hud( "weapon_hornetgun", "v_hgun", NULL, Hornetgun_ViewSkin, NULL, LoadBadges, Badge, "hud_hornetgun_mode1", "hud_hornetgun_mode3", "hud_hornetgun_lr" );
