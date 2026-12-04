// What the bot needs from the game, taken from the table that hl.so hands over.
#include "extdll.h"
#include "rcbot_host.h"

const rcbot_host_t* g_pRcbotHost = nullptr;

// must be called before GiveFnptrsToDll; 0 = the game and the bot do not match
extern "C" int rcbot_embed_set_host(const rcbot_host_t* pHost)
{
	if (pHost == nullptr || pHost->version != RCBOT_HOST_VERSION || pHost->size != sizeof(rcbot_host_t))
		return 0;
	g_pRcbotHost = pHost;
	return 1;
}

extern "C" int rcbot_mod_GetEntityAPI(DLL_FUNCTIONS* pTable, int interfaceVersion)
{
	return g_pRcbotHost->GetEntityAPI(pTable, interfaceVersion);
}

extern "C" int rcbot_mod_GetNewDLLFunctions(NEW_DLL_FUNCTIONS*, int*)
{
	return 0;
}

extern "C" int Rl_TripBeams(float (*pOut)[7], int iMax)
{
	return g_pRcbotHost->TripBeams(pOut, iMax);
}

extern "C" int Rl_TripAmmo(edict_t* pEdict)
{
	return g_pRcbotHost->TripAmmo(pEdict);
}

extern "C" void Rl_TripCount(const edict_t* pOwner, int* piOwn, int* piAll)
{
	g_pRcbotHost->TripCount(pOwner, piOwn, piAll);
}

bool RcrDoorEnds(edict_t* pDoor, float* pClosed, float* pOpen)
{
	return g_pRcbotHost->DoorEnds(pDoor, pClosed, pOpen);
}

bool RcrButtonReady(edict_t* pButton)
{
	return g_pRcbotHost->ButtonReady(pButton);
}

bool RcrAllied(edict_t* pOne, edict_t* pOther)
{
	return g_pRcbotHost->Allied(pOne, pOther);
}

bool RcrServant(edict_t* pEdict)
{
	return g_pRcbotHost->Servant(pEdict);
}
