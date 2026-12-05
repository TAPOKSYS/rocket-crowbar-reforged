

/*
 * Copyright (c) 2001-2003 Will Day <willday@hpgx.net>
 *
 *    This file is part of Metamod.
 *
 *    Metamod is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    Metamod is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with Metamod; if not, write to the Free Software Foundation,
 *    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *    In addition, as a special exception, the author gives permission to
 *    link the code of this program with the Half-Life Game Engine ("HL
 *    Engine") and Modified Game Libraries ("MODs") developed by Valve,
 *    L.L.C ("Valve").  You must obey the GNU General Public License in all
 *    respects for all of the code used other than the HL Engine and MODs
 *    from Valve.  If you modify this file, you may extend this exception
 *    to your version of the file, but you are not obligated to do so.  If
 *    you do not wish to do so, delete this exception statement from your
 *    version.
 *
 */

#include <extdll.h>

#include "studioapi.h"
#include "metamod.h"
#include "osdep.h"
#include "log_meta.h"


C_DLLEXPORT int Server_GetBlendingInterface(int version,
		struct sv_blending_interface_s **ppinterface,
		struct engine_studio_api_s *pstudio,
		float (*rotationmatrix)[3][4],
		float (*bonetransform)[MAXSTUDIOBONES][3][4]) 
{
	static GETBLENDAPI_FN getblend=NULL;
	static int missing=0;


	META_DEBUG(6, ("called: Server_GetBlendingInterface; version=%d", version));
	if(missing) {
		META_DEBUG(6, ("Skipping Server_GetBlendingInterface; was previously found missing"));
		return(0);
	}
	if(!getblend) {
		META_DEBUG(6, ("Looking up Server_GetBlendingInterface"));
		getblend = (GETBLENDAPI_FN) DLSYM(GameDLL.handle, 
				"Server_GetBlendingInterface");
	}
	if(!getblend) {
		META_DEBUG(6, ("Couldn't find Server_GetBlendingInterface in game DLL '%s': %s", GameDLL.name, DLERROR()));
		missing=1;
		return(0);
	}
	META_DEBUG(6, ("Calling Server_GetBlendingInterface"));
	return((getblend)(version, ppinterface, pstudio, rotationmatrix, 
			bonetransform));
}
