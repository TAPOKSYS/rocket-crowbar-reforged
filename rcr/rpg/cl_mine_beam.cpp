#include "hud/hud.h"
#include "cl_util.h"
#include "const.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "com_model.h"
#include "triangleapi.h"
#include "render/triangle_render_registry.h"
#include "mine_beam.h"

extern Vector v_origin;

#define TURRET_BEAM_TAPER_FROM  ( 2.0f / 3.0f )
#define TURRET_BEAM_TAPER_STEPS 8
#define TURRET_BEAM_MAX         32

static cl_entity_t *s_pBeams[TURRET_BEAM_MAX];
static int s_iBeams;

bool TurretBeam_Add( cl_entity_t *ent )
{
	if ( ent->curstate.renderfx != TURRET_BEAM_RENDERFX )
		return false;

	if ( s_iBeams < TURRET_BEAM_MAX )
		s_pBeams[s_iBeams++] = ent;
	return true;
}

static void TurretBeam_Draw( cl_entity_t *ent )
{
	model_t *pSprite = gEngfuncs.hudGetModelByIndex( ent->curstate.modelindex );
	if ( !pSprite || !gEngfuncs.pTriAPI->SpriteTexture( pSprite, 0 ) )
		return;

	const Vector vecStart = ent->curstate.origin;
	const Vector vecDir   = Vector( ent->curstate.angles ) - vecStart;
	const float flHalf    = ent->curstate.scale * 0.5f;
	const float flAlpha   = ent->curstate.renderamt / 255.0f;

	Vector vecLeft[TURRET_BEAM_TAPER_STEPS + 2], vecRight[TURRET_BEAM_TAPER_STEPS + 2];
	float flAlong[TURRET_BEAM_TAPER_STEPS + 2];

	for ( int i = 0; i < TURRET_BEAM_TAPER_STEPS + 2; i++ )
	{
		const float flTail = i ? (float)( i - 1 ) / TURRET_BEAM_TAPER_STEPS : 0.0f;
		flAlong[i]         = i ? TURRET_BEAM_TAPER_FROM + ( 1.0f - TURRET_BEAM_TAPER_FROM ) * flTail : 0.0f;

		const Vector vecPoint = vecStart + vecDir * flAlong[i];
		Vector vecSide        = CrossProduct( vecDir, vecPoint - v_origin ).Normalize();
		vecSide               = vecSide * ( flHalf * ( 1.0f - flTail ) );
		vecLeft[i]            = vecPoint - vecSide;
		vecRight[i]           = vecPoint + vecSide;
	}

	gEngfuncs.pTriAPI->Color4f( ent->curstate.rendercolor.r / 255.0f, ent->curstate.rendercolor.g / 255.0f, ent->curstate.rendercolor.b / 255.0f, flAlpha );
	gEngfuncs.pTriAPI->Begin( TRI_QUADS );
	for ( int i = 0; i < TURRET_BEAM_TAPER_STEPS + 1; i++ )
	{
		gEngfuncs.pTriAPI->TexCoord2f( 0.0f, flAlong[i] );
		gEngfuncs.pTriAPI->Vertex3fv( vecLeft[i] );
		gEngfuncs.pTriAPI->TexCoord2f( 1.0f, flAlong[i] );
		gEngfuncs.pTriAPI->Vertex3fv( vecRight[i] );
		gEngfuncs.pTriAPI->TexCoord2f( 1.0f, flAlong[i + 1] );
		gEngfuncs.pTriAPI->Vertex3fv( vecRight[i + 1] );
		gEngfuncs.pTriAPI->TexCoord2f( 0.0f, flAlong[i + 1] );
		gEngfuncs.pTriAPI->Vertex3fv( vecLeft[i + 1] );
	}
	gEngfuncs.pTriAPI->End();
}

static void TurretBeam_DrawAll( void )
{
	if ( !s_iBeams )
		return;

	gEngfuncs.pTriAPI->RenderMode( kRenderTransAdd );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	for ( int i = 0; i < s_iBeams; i++ )
		TurretBeam_Draw( s_pBeams[i] );
	gEngfuncs.pTriAPI->CullFace( TRI_FRONT );
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
	s_iBeams = 0;
}

REGISTER_TRANSPARENT_TRIANGLE_RENDERER( TurretBeam_DrawAll )
