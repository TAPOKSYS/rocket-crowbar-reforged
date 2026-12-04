#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "weapons/weapon_base.h"
#include "weapons/ammo_base.h"
#include "items/item_registry.h"
#include "core/player.h"
#include "gameplay/gamerules.h"

IMPLEMENT_SIMPLE_AMMO( CMP5AmmoClip, ammo_mp5clip, "models/w_9mmARclip.mdl", "9mm", AMMO_MP5CLIP_GIVE, _9MM_MAX_CARRY, "items/9mmclip1.wav" )
LINK_ENTITY_TO_CLASS( ammo_9mmAR, CMP5AmmoClip );
REGISTER_ITEM( ammo_9mmAR, 0 );

IMPLEMENT_SIMPLE_AMMO( CMP5Chainammo, ammo_9mmbox, "models/w_chainammo.mdl", "9mm", AMMO_CHAINBOX_GIVE, _9MM_MAX_CARRY, "items/9mmclip1.wav" )

IMPLEMENT_SIMPLE_AMMO( CMP5AmmoGrenade, ammo_mp5grenades, "models/w_ARgrenade.mdl", "ARgrenades", AMMO_M203BOX_GIVE, M203_GRENADE_MAX_CARRY, "items/9mmclip1.wav" )
LINK_ENTITY_TO_CLASS( ammo_ARgrenades, CMP5AmmoGrenade );
REGISTER_ITEM( ammo_ARgrenades, 0 );
