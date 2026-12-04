#include "hud/hud.h"
#include "cl_util.h"
#include "const.h"
#include "r_efx.h"
#include "beamdef.h"
#include "parsemsg.h"

#define CROWBAR_TRAILS 32

struct CrowbarTrail
{
	BEAM *pBeam;
	int iEntity;
	float flHue;
};

static CrowbarTrail s_CrowbarTrails[CROWBAR_TRAILS];
static int s_iNextCrowbarTrail = 0;

static void CrowbarTrail_Color( float flHue, float &r, float &g, float &b )
{
	if ( flHue <= 1 )
	{
		r = 1 - flHue;
		g = flHue;
		b = 0;
	}
	else if ( flHue <= 2 )
	{
		r = 0;
		g = 2 - flHue;
		b = flHue - 1;
	}
	else
	{
		r = flHue - 2;
		g = 0;
		b = 3 - flHue;
	}
}

int __MsgFunc_CbarTrail( const char *pszName, int iSize, void *pbuf )
{
	BEGIN_READ( pbuf, iSize );
	const int iEntity = READ_SHORT();

	int iModel = 0;
	if ( !iEntity || !gEngfuncs.CL_LoadModel( "sprites/smoke.spr", &iModel ) )
		return 1;

	CrowbarTrail &trail = s_CrowbarTrails[s_iNextCrowbarTrail];
	s_iNextCrowbarTrail = ( s_iNextCrowbarTrail + 1 ) % CROWBAR_TRAILS;

	trail.iEntity = iEntity;
	trail.flHue   = gEngfuncs.pfnRandomFloat( 0, 3 );

	float r, g, b;
	CrowbarTrail_Color( trail.flHue, r, g, b );
	trail.pBeam = gEngfuncs.pEfxAPI->R_BeamFollow( iEntity, iModel, 5, 5, r, g, b, 0.8 );
	return 1;
}

void CrowbarTrails_Update( float flFrametime, float flTime )
{
	for ( CrowbarTrail &trail : s_CrowbarTrails )
	{
		if ( !trail.pBeam )
			continue;

		if ( trail.pBeam->die < flTime || ( trail.pBeam->startEntity & 0xFFF ) != trail.iEntity )
		{
			trail.pBeam = NULL;
			continue;
		}

		trail.flHue += flFrametime * 1.5f;
		if ( trail.flHue > 3 )
			trail.flHue -= 3;
		CrowbarTrail_Color( trail.flHue, trail.pBeam->r, trail.pBeam->g, trail.pBeam->b );
	}
}
