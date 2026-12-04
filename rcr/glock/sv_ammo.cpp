#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "weapons/weapon_base.h"
#include "weapons/ammo_base.h"
#include "items/item_registry.h"
#include "core/player.h"
#include "gameplay/gamerules.h"

IMPLEMENT_SIMPLE_AMMO( CGlockAmmo, ammo_glockclip, "models/w_9mmclip.mdl", "9mm", AMMO_GLOCKCLIP_GIVE, _9MM_MAX_CARRY, "items/9mmclip1.wav" )
LINK_ENTITY_TO_CLASS( ammo_9mmclip, CGlockAmmo );
REGISTER_ITEM( ammo_9mmclip, 0 );
