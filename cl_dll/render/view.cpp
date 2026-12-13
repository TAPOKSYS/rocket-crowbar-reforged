#include "view_local.h"
#include "hud/weapon_hud.h"


vec3_t v_origin, v_angles, v_cl_angles, v_sim_org, v_lastAngles;
float v_frametime, v_lastDistance;
float v_cameraRelaxAngle = 5.0f;
float v_cameraFocusAngle = 35.0f;
int v_cameraMode         = CAM_MODE_FOCUS;
qboolean v_resetCamera   = 1;

vec3_t ev_punchangle;

cvar_t *scr_ofsx;
cvar_t *scr_ofsy;
cvar_t *scr_ofsz;

cvar_t *v_centermove;
cvar_t *v_centerspeed;

cvar_t *cl_bobcycle;
cvar_t *cl_bob;
cvar_t *cl_bobup;
cvar_t *cl_waterdist;
cvar_t *cl_chasedist;

cvar_t v_iyaw_cycle   = { "v_iyaw_cycle", "2", 0, 2 };
cvar_t v_iroll_cycle  = { "v_iroll_cycle", "0.5", 0, 0.5 };
cvar_t v_ipitch_cycle = { "v_ipitch_cycle", "1", 0, 1 };
cvar_t v_iyaw_level   = { "v_iyaw_level", "0.3", 0, 0.3 };
cvar_t v_iroll_level  = { "v_iroll_level", "0.1", 0, 0.1 };
cvar_t v_ipitch_level = { "v_ipitch_level", "0.3", 0, 0.3 };

float v_idlescale;
float vJumpOrigin[3];
float vJumpAngles[3];






void V_CalcIntermissionRefdef( struct ref_params_s *pparams )
{
	cl_entity_t *ent, *view;
	float old;

	ent = gEngfuncs.GetLocalPlayer();

	view = gEngfuncs.GetViewModel();

	VectorCopy( pparams->simorg, pparams->vieworg );
	VectorCopy( pparams->cl_viewangles, pparams->viewangles );

	view->model = NULL;

	old         = v_idlescale;
	v_idlescale = 1;

	V_AddIdle( pparams );

	if ( gEngfuncs.IsSpectateOnly() )
	{
		VectorCopy( gHUD.m_Spectator.m_cameraOrigin, pparams->vieworg );
		VectorCopy( gHUD.m_Spectator.m_cameraAngles, pparams->viewangles );
	}

	v_idlescale = old;

	v_cl_angles = pparams->cl_viewangles;
	v_origin    = pparams->vieworg;
	v_angles    = pparams->viewangles;
}

#define ORIGIN_BACKUP 64
#define ORIGIN_MASK ( ORIGIN_BACKUP - 1 )

typedef struct
{
	float Origins[ORIGIN_BACKUP][3];
	float OriginTime[ORIGIN_BACKUP];

	float Angles[ORIGIN_BACKUP][3];
	float AngleTime[ORIGIN_BACKUP];

	int CurrentOrigin;
	int CurrentAngle;
} viewinterp_t;






void V_CalcNormalRefdef( struct ref_params_s *pparams )
{
	cl_entity_t *ent, *view;
	int i;
	vec3_t angles;
	float bob, waterOffset;
	static viewinterp_t ViewInterp;

	static float oldz = 0;
	static float lasttime;

	vec3_t camAngles, camForward, camRight, camUp;
	cl_entity_t *pwater;

	V_DriftPitch( pparams );

	if ( gEngfuncs.IsSpectateOnly() )
	{
		ent = gEngfuncs.GetEntityByIndex( g_iUser2 );
	}
	else
	{
		ent = gEngfuncs.GetLocalPlayer();
	}

	view = gEngfuncs.GetViewModel();

	bob = V_CalcBob( pparams );

	VectorCopy( pparams->simorg, pparams->vieworg );
	pparams->vieworg[2] += ( bob );
	VectorAdd( pparams->vieworg, pparams->viewheight, pparams->vieworg );

	VectorCopy( pparams->cl_viewangles, pparams->viewangles );

	gEngfuncs.V_CalcShake();
	gEngfuncs.V_ApplyShake( pparams->vieworg, pparams->viewangles, 1.0 );


	pparams->vieworg[0] += 1.0 / 32;
	pparams->vieworg[1] += 1.0 / 32;
	pparams->vieworg[2] += 1.0 / 32;


	waterOffset = 0;
	if ( pparams->waterlevel >= 2 )
	{
		int i, contents, waterDist, waterEntity;
		vec3_t point;
		waterDist = cl_waterdist->value;

		if ( pparams->hardware )
		{
			waterEntity = gEngfuncs.PM_WaterEntity( pparams->simorg );
			if ( waterEntity >= 0 && waterEntity < pparams->max_entities )
			{
				pwater = gEngfuncs.GetEntityByIndex( waterEntity );
				if ( pwater && ( pwater->model != NULL ) )
				{
					waterDist += ( pwater->curstate.scale * 16 );
				}
			}
		}
		else
		{
			waterEntity = 0;
		}

		VectorCopy( pparams->vieworg, point );

		if ( pparams->waterlevel == 2 )
		{
			point[2] -= waterDist;
			for ( i = 0; i < waterDist; i++ )
			{
				contents = gEngfuncs.PM_PointContents( point, NULL );
				if ( contents > CONTENTS_WATER )
					break;
				point[2] += 1;
			}
			waterOffset = ( point[2] + waterDist ) - pparams->vieworg[2];
		}
		else
		{
			point[2] += waterDist;

			for ( i = 0; i < waterDist; i++ )
			{
				contents = gEngfuncs.PM_PointContents( point, NULL );
				if ( contents <= CONTENTS_WATER )
					break;
				point[2] -= 1;
			}
			waterOffset = ( point[2] - waterDist ) - pparams->vieworg[2];
		}
	}

	pparams->vieworg[2] += waterOffset;

	V_CalcViewRoll( pparams );

	V_AddIdle( pparams );

	VectorCopy( pparams->cl_viewangles, angles );

	AngleVectors( angles, pparams->forward, pparams->right, pparams->up );

	if ( pparams->maxclients <= 1 )
	{
		for ( i = 0; i < 3; i++ )
		{
			pparams->vieworg[i] += scr_ofsx->value * pparams->forward[i] + scr_ofsy->value * pparams->right[i] + scr_ofsz->value * pparams->up[i];
		}
	}

	if ( CL_IsThirdPerson() )
	{
		vec3_t ofs;

		ofs[0] = ofs[1] = ofs[2] = 0.0;

		CL_CameraOffset( (float *)&ofs );

		VectorCopy( ofs, camAngles );
		camAngles[ROLL] = 0;

		AngleVectors( camAngles, camForward, camRight, camUp );

		for ( i = 0; i < 3; i++ )
		{
			pparams->vieworg[i] += -ofs[2] * camForward[i];
		}
	}

	VectorCopy( pparams->cl_viewangles, view->angles );

	V_CalcGunAngle( pparams );

	VectorCopy( pparams->simorg, view->origin );
	view->origin[2] += ( waterOffset );
	VectorAdd( view->origin, pparams->viewheight, view->origin );

	gEngfuncs.V_ApplyShake( view->origin, view->angles, 0.9 );

	for ( i = 0; i < 3; i++ )
	{
		view->origin[i] += bob * 0.4 * pparams->forward[i];
	}
	view->origin[2] += bob;

	view->angles[YAW] -= bob * 0.5;
	view->angles[ROLL] -= bob * 1;
	view->angles[PITCH] -= bob * 0.3;

	view->origin[2] -= 1;

	if ( pparams->viewsize == 110 )
	{
		view->origin[2] += 1;
	}
	else if ( pparams->viewsize == 100 )
	{
		view->origin[2] += 2;
	}
	else if ( pparams->viewsize == 90 )
	{
		view->origin[2] += 1;
	}
	else if ( pparams->viewsize == 80 )
	{
		view->origin[2] += 0.5;
	}

	VectorAdd( pparams->viewangles, pparams->punchangle, pparams->viewangles );

	VectorAdd( pparams->viewangles, (float *)&ev_punchangle, pparams->viewangles );

	V_DropPunchAngle( pparams->frametime, (float *)&ev_punchangle );

#if 1
	if ( !pparams->smoothing && pparams->onground && pparams->simorg[2] - oldz > 0 )
	{
		float steptime;

		steptime = pparams->time - lasttime;
		if ( steptime < 0 )
			steptime = 0;

		oldz += steptime * 150;
		if ( oldz > pparams->simorg[2] )
			oldz = pparams->simorg[2];
		if ( pparams->simorg[2] - oldz > 18 )
			oldz = pparams->simorg[2] - 18;
		pparams->vieworg[2] += oldz - pparams->simorg[2];
		view->origin[2] += oldz - pparams->simorg[2];
	}
	else
	{
		oldz = pparams->simorg[2];
	}
#endif

	{
		static float lastorg[3];
		vec3_t delta;

		VectorSubtract( pparams->simorg, lastorg, delta );

		if ( Length( delta ) != 0.0 )
		{
			VectorCopy( pparams->simorg, ViewInterp.Origins[ViewInterp.CurrentOrigin & ORIGIN_MASK] );
			ViewInterp.OriginTime[ViewInterp.CurrentOrigin & ORIGIN_MASK] = pparams->time;
			ViewInterp.CurrentOrigin++;

			VectorCopy( pparams->simorg, lastorg );
		}
	}

	if ( cl_vsmoothing && cl_vsmoothing->value &&
	     ( pparams->smoothing && ( pparams->maxclients > 1 ) ) )
	{
		int foundidx;
		int i;
		float t;

		if ( cl_vsmoothing->value < 0.0 )
		{
			gEngfuncs.Cvar_SetValue( "cl_vsmoothing", 0.0 );
		}

		t = pparams->time - cl_vsmoothing->value;

		for ( i = 1; i < ORIGIN_MASK; i++ )
		{
			foundidx = ViewInterp.CurrentOrigin - 1 - i;
			if ( ViewInterp.OriginTime[foundidx & ORIGIN_MASK] <= t )
				break;
		}

		if ( i < ORIGIN_MASK && ViewInterp.OriginTime[foundidx & ORIGIN_MASK] != 0.0 )
		{
			vec3_t delta;
			double frac;
			double dt;
			vec3_t neworg;

			dt = ViewInterp.OriginTime[( foundidx + 1 ) & ORIGIN_MASK] - ViewInterp.OriginTime[foundidx & ORIGIN_MASK];
			if ( dt > 0.0 )
			{
				frac = ( t - ViewInterp.OriginTime[foundidx & ORIGIN_MASK] ) / dt;
				frac = min( 1.0, frac );
				VectorSubtract( ViewInterp.Origins[( foundidx + 1 ) & ORIGIN_MASK], ViewInterp.Origins[foundidx & ORIGIN_MASK], delta );
				VectorMA( ViewInterp.Origins[foundidx & ORIGIN_MASK], frac, delta, neworg );

				if ( Length( delta ) < 64 )
				{
					VectorSubtract( neworg, pparams->simorg, delta );

					VectorAdd( pparams->simorg, delta, pparams->simorg );
					VectorAdd( pparams->vieworg, delta, pparams->vieworg );
					VectorAdd( view->origin, delta, view->origin );
				}
			}
		}
	}

	v_angles     = pparams->viewangles;
	v_lastAngles = pparams->viewangles;
	if ( CL_IsThirdPerson() )
	{
		VectorCopy( camAngles, pparams->viewangles );
		float pitch = camAngles[0];

		if ( pitch > 180 )
			pitch -= 360.0;
		else if ( pitch < -180 )
			pitch += 360;

		pitch /= -3.0;

		ent->angles[0]             = pitch;
		ent->curstate.angles[0]    = pitch;
		ent->prevstate.angles[0]   = pitch;
		ent->latched.prevangles[0] = pitch;
	}

	if ( pparams->viewentity > pparams->maxclients )
	{
		cl_entity_t *viewentity;
		viewentity = gEngfuncs.GetEntityByIndex( pparams->viewentity );
		if ( viewentity )
		{
			VectorCopy( viewentity->origin, pparams->vieworg );
			VectorCopy( viewentity->angles, pparams->viewangles );

			v_angles = pparams->viewangles;
		}
	}

	static const int s_pulse[4] = { 1, 2, 3, 2 };
	const int iPulse            = s_pulse[(int)( pparams->time * 6.0f ) & 3];
	const WeaponHud *pHud = NULL;
	for ( const WeaponHud *p = WeaponHud::List(); p && view->model && !pHud; p = p->pNext )
	{
		if ( ( p->pszViewModel && strstr( view->model->name, p->pszViewModel ) ) ||
		     ( p->pszViewModel2 && strstr( view->model->name, p->pszViewModel2 ) ) )
			pHud = p;
	}
	if ( pHud && pHud->pfnViewModel )
		pHud->pfnViewModel( view, pparams, iPulse );
	else
		view->curstate.skin = ( pHud && pHud->pfnViewSkin ) ? pHud->pfnViewSkin( iPulse ) : 0;

	VectorCopy( view->origin, view->curstate.origin );
	VectorCopy( view->origin, view->latched.prevorigin );
	VectorCopy( view->angles, view->curstate.angles );
	VectorCopy( view->angles, view->latched.prevangles );

	lasttime = pparams->time;

	v_origin = pparams->vieworg;
}






extern "C" void CL_DLLEXPORT V_CalcRefdef( struct ref_params_s *pparams )
{
	if ( pparams->intermission )
	{
		V_CalcIntermissionRefdef( pparams );
	}
	else if ( pparams->spectator || g_iUser1 )
	{
		V_CalcSpectatorRefdef( pparams );
	}
	else if ( !pparams->paused )
	{
		V_CalcNormalRefdef( pparams );
	}
}

int V_FindViewModelByWeaponModel( int weaponindex )
{

	static char *modelmap[][2] = {

#ifdef _TFC
	    { "models/p_mini.mdl", "models/v_tfac.mdl" },
	    { "models/p_sniper.mdl", "models/v_tfc_sniper.mdl" },
	    { "models/p_umbrella.mdl", "models/v_umbrella.mdl" },
	    { "models/p_crowbar.mdl", "models/v_tfc_crowbar.mdl" },
	    { "models/p_spanner.mdl", "models/v_tfc_spanner.mdl" },
	    { "models/p_knife.mdl", "models/v_tfc_knife.mdl" },
	    { "models/p_medkit.mdl", "models/v_tfc_medkit.mdl" },
	    { "models/p_egon.mdl", "models/v_flame.mdl" },
	    { "models/p_glauncher.mdl", "models/v_tfgl.mdl" },
	    { "models/p_rpg.mdl", "models/v_tfc_rpg.mdl" },
	    { "models/p_nailgun.mdl", "models/v_tfc_nailgun.mdl" },
	    { "models/p_snailgun.mdl", "models/v_tfc_supernailgun.mdl" },
	    { "models/p_9mmhandgun.mdl", "models/v_tfc_railgun.mdl" },
	    { "models/p_srpg.mdl", "models/v_tfc_rpg.mdl" },
	    { "models/p_smallshotgun.mdl", "models/v_tfc_12gauge.mdl" },
	    { "models/p_shotgun.mdl", "models/v_tfc_shotgun.mdl" },
	    { "models/p_spygun.mdl", "models/v_tfc_pistol.mdl" },
#endif
	    { "models/p_crossbow.mdl", "models/v_crossbow.mdl" },
	    { "models/p_crowbar.mdl", "models/v_crowbar.mdl" },
	    { "models/p_saber.mdl", "models/v_saber.mdl" },
	    { "models/p_sniper.mdl", "models/v_sniper.mdl" },
	    { "models/p_blaster.mdl", "models/v_blaster.mdl" },
	    { "models/p_egon.mdl", "models/v_egon.mdl" },
	    { "models/p_gauss.mdl", "models/v_gauss.mdl" },
	    { "models/p_9mmhandgun.mdl", "models/v_9mmhandgun.mdl" },
	    { "models/p_grenade.mdl", "models/v_grenade.mdl" },
	    { "models/p_hgun.mdl", "models/v_hgun.mdl" },
	    { "models/p_9mmAR.mdl", "models/v_9mmAR.mdl" },
	    { "models/p_357.mdl", "models/v_357.mdl" },
	    { "models/p_rpg.mdl", "models/v_rpg.mdl" },
	    { "models/p_shotgun.mdl", "models/v_shotgun.mdl" },
	    { "models/p_squeak.mdl", "models/v_squeak.mdl" },
	    { "models/p_tripmine.mdl", "models/v_tripmine.mdl" },
	    { "models/p_rcr_crab.mdl", "models/v_rcr_crab.mdl" },
	    { "models/p_rcr_box.mdl", "models/v_rcr_box.mdl" },
	    { NULL, NULL } };

	struct model_s *weaponModel = IEngineStudio.GetModelByIndex( weaponindex );

	if ( weaponModel )
	{
		int len = strlen( weaponModel->name );
		int i   = 0;

		while ( modelmap[i] != NULL )
		{
			if ( !strnicmp( weaponModel->name, modelmap[i][0], len ) )
			{
				return gEngfuncs.pEventAPI->EV_FindModelIndex( modelmap[i][1] );
			}
			i++;
		}

		return 0;
	}
	else
		return 0;
}





void V_Init( void )
{
	gEngfuncs.pfnAddCommand( "centerview", V_StartPitchDrift );

	scr_ofsx = gEngfuncs.pfnRegisterVariable( "scr_ofsx", "0", 0 );
	scr_ofsy = gEngfuncs.pfnRegisterVariable( "scr_ofsy", "0", 0 );
	scr_ofsz = gEngfuncs.pfnRegisterVariable( "scr_ofsz", "0", 0 );

	v_centermove  = gEngfuncs.pfnRegisterVariable( "v_centermove", "0.15", 0 );
	v_centerspeed = gEngfuncs.pfnRegisterVariable( "v_centerspeed", "500", 0 );

	cl_bobcycle  = gEngfuncs.pfnRegisterVariable( "cl_bobcycle", "0.8", 0 );
	cl_bob       = gEngfuncs.pfnRegisterVariable( "cl_bob", "0.01", FCVAR_ARCHIVE );
	cl_bobup     = gEngfuncs.pfnRegisterVariable( "cl_bobup", "0.5", 0 );
	cl_waterdist = gEngfuncs.pfnRegisterVariable( "cl_waterdist", "4", 0 );
	cl_chasedist = gEngfuncs.pfnRegisterVariable( "cl_chasedist", "112", 0 );
}

