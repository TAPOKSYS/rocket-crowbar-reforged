#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "weapons/weapon_base.h"
#include "weapons/ammo_base.h"
#include "items/item_registry.h"
#include "core/player.h"
#include "gameplay/gamerules.h"

IMPLEMENT_SIMPLE_AMMO( CEgonAmmo, ammo_egonclip, "models/w_chainammo.mdl", "uranium", AMMO_URANIUMBOX_GIVE, URANIUM_MAX_CARRY, "items/9mmclip1.wav" )
