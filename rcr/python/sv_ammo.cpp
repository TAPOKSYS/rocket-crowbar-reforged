#include "core/extdll.h"
#include "core/util.h"
#include "core/cbase.h"
#include "weapons/weapon_base.h"
#include "weapons/ammo_base.h"
#include "items/item_registry.h"
#include "core/player.h"
#include "gameplay/gamerules.h"

IMPLEMENT_SIMPLE_AMMO( CPythonAmmo, ammo_357, "models/w_357ammobox.mdl", "357", AMMO_357BOX_GIVE, _357_MAX_CARRY, "items/9mmclip1.wav" )
