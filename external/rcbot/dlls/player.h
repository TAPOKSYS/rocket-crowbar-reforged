#ifndef __PLAYER_H__
#define __PLAYER_H__

#include <cstdint>

#include "basemonster.h"
#include "bot.h"
#include "cbase.h"
#include "cdll_dll.h"
#include "const.h"
#include "eiface.h"
#include "progdefs.h"
#include "util.h"
#include "vector.h"

constexpr int PLAYER_FATAL_FALL_SPEED = 1024;
constexpr int PLAYER_MAX_SAFE_FALL_SPEED = 580;
constexpr float DAMAGE_FOR_FALL_SPEED = 100.0f / (PLAYER_FATAL_FALL_SPEED - PLAYER_MAX_SAFE_FALL_SPEED);
constexpr int PLAYER_MIN_BOUNCE_SPEED = 200;
constexpr float PLAYER_FALL_PUNCH_THRESHHOLD = 350.0f;

enum PlayerPhysicsFlags : std::uint8_t
{
	PFLAG_ONLADDER = (1 << 0),
	PFLAG_ONSWING = (1 << 0),
	PFLAG_ONTRAIN = (1 << 1),
	PFLAG_ONBARNACLE = (1 << 2),
	PFLAG_DUCKING = (1 << 3),
	PFLAG_USING = (1 << 4),
	PFLAG_OBSERVER = (1 << 5),
};

constexpr int CSUITPLAYLIST = 4;

constexpr bool SUIT_GROUP = true;
constexpr bool SUIT_SENTENCE = false;

constexpr int SUIT_REPEAT_OK = 0;
constexpr int SUIT_NEXT_IN_30SEC = 30;
constexpr int SUIT_NEXT_IN_1MIN = 60;
constexpr int SUIT_NEXT_IN_5MIN = 300;
constexpr int SUIT_NEXT_IN_10MIN = 600;
constexpr int SUIT_NEXT_IN_30MIN = 1800;
constexpr int SUIT_NEXT_IN_1HOUR = 3600;

constexpr int CSUITNOREPEAT = 32;

constexpr const char* SOUND_FLASHLIGHT_ON = "items/flashlight1.wav";
constexpr const char* SOUND_FLASHLIGHT_OFF = "items/flashlight1.wav";

constexpr int TEAM_NAME_LENGTH = 16;

enum class PlayerAnim : std::uint8_t
{
	Idle,
	Walk,
	Jump,
	SuperJump,
	Die,
	Attack1,
};

constexpr int MAX_ID_RANGE = 2048;
constexpr int SBAR_STRING_SIZE = 128;

enum class SbarData : std::uint8_t
{
	TargetName = 1,
	TargetHealth,
	TargetArmor,
	End,
};

constexpr float CHAT_INTERVAL = 1.0f;

class CBasePlayer : public CBaseMonster
{
public:
	int					random_seed;

	int					m_iPlayerSound;
	int					m_iTargetVolume;
	int					m_iWeaponVolume;
	int					m_iExtraSoundTypes;
	int					m_iWeaponFlash;
	float				m_flStopExtraSoundTime;

	float				m_flFlashLightTime;
	int					m_iFlashBattery;

	int					m_afButtonLast;
	int					m_afButtonPressed;
	int					m_afButtonReleased;

	edict_t* m_pentSndLast;
	float				m_flSndRoomtype;
	float				m_flSndRange;

	float				m_flFallVelocity;

	int					m_rgItems[MAX_ITEMS];
	int					m_fKnownItem;
	int					m_fNewAmmo;

	unsigned			m_afPhysicsFlags;
	float				m_fNextSuicideTime;

	float				m_flTimeStepSound;
	float				m_flTimeWeaponIdle;
	float				m_flSwimTime;
	float				m_flDuckTime;
	float				m_flWallJumpTime;

	float				m_flSuitUpdate;
	int					m_rgSuitPlayList[CSUITPLAYLIST];
	int					m_iSuitPlayNext;
	int					m_rgiSuitNoRepeat[CSUITNOREPEAT];
	float				m_rgflSuitNoRepeatTime[CSUITNOREPEAT];
	int					m_lastDamageAmount;
	float				m_tbdPrev;

	float				m_flgeigerRange;
	float				m_flgeigerDelay;
	int					m_igeigerRangePrev;
	int					m_iStepLeft;
	char				m_szTextureName[CBTEXTURENAMEMAX];
	char				m_chTextureType;

	int					m_idrowndmg;
	int					m_idrownrestored;

	int					m_bitsHUDDamage;
	bool				m_fInitHUD;
	bool				m_fGameHUDInitialized;
	int					m_iTrain;
	bool				m_fWeapon;

	EHANDLE				m_pTank;
	float				m_fDeadTime;

	bool			m_fNoPlayerSound;
	bool			m_fLongJump;

	float       m_tSneaking;
	int			m_iUpdateTime;
	int			m_iClientHealth;
	int			m_iClientBattery;
	int			m_iHideHUD;
	int			m_iClientHideHUD;
	int			m_iFOV;
	int			m_iClientFOV;
	CBasePlayerItem* m_rgpPlayerItems[MAX_ITEM_TYPES];
	CBasePlayerItem* m_pActiveItem;
	CBasePlayerItem* m_pClientActiveItem;
	CBasePlayerItem* m_pLastItem;
	int	m_rgAmmo[MAX_AMMO_SLOTS];
	int	m_rgAmmoLast[MAX_AMMO_SLOTS];

	Vector				m_vecAutoAim;
	bool				m_fOnTarget;
	int					m_iDeaths;
	float				m_iRespawnFrames;

	int m_lastx, m_lasty;

	int m_nCustomSprayFrames;
	float	m_flNextDecalTime;

	char m_szTeamName[TEAM_NAME_LENGTH];

	void Spawn();
	void Pain();

	void Jump();
	void Duck();
	void PreThink();
	void PostThink();
	Vector GetGunPosition();
	int TakeHealth(float flHealth, int bitsDamageType);
	void TraceAttack(entvars_t* pevAttacker, float flDamage, Vector vecDir, TraceResult* ptr, int bitsDamageType);
	int TakeDamage(entvars_t* pevInflictor, entvars_t* pevAttacker, float flDamage, int bitsDamageType);
	void Killed(entvars_t* pevAttacker, int iGib);

	Vector BodyTarget(const Vector& posSrc)
	{
		return Center() + pev->view_ofs * RANDOM_FLOAT(0.5f, 1.1f);
	}

	void StartSneaking() { m_tSneaking = gpGlobals->time - 1; }
	void StopSneaking() { m_tSneaking = gpGlobals->time + 30; }
	bool IsSneaking() const { return m_tSneaking <= gpGlobals->time; }
	bool IsAlive()
	{
		return pev->deadflag == DEAD_NO && pev->health > 0;
	}

	bool ShouldFadeOnDeath() override { return false; }
	bool IsPlayer() { return true; }

	virtual bool IsNetClient() { return true; }
	const char* TeamID();

	int		Save(CSave& save);
	int		Restore(CRestore& restore);
	void RenewItems();
	void PackDeadPlayerItems();
	void RemoveAllItems(bool removeSuit);
	bool SwitchWeapon(CBasePlayerItem* pWeapon);

	void UpdateClientData();

	static	TYPEDESCRIPTION m_playerSaveData[];

	int				ObjectCaps() { return CBaseMonster::ObjectCaps() & ~FCAP_ACROSS_TRANSITION; }
	void			Precache();
	bool			IsOnLadder();
	bool			FlashlightIsOn();
	void			FlashlightTurnOn();
	void			FlashlightTurnOff();

	void UpdatePlayerSound();
	void DeathSound();

	int Classify();
	void SetAnimation(PlayerAnim playerAnim);
	void SetWeaponAnimType(const char* szExtention);
	char m_szAnimExtention[32];

	void ImpulseCommands();
	void CheatImpulseCommands(int iImpulse);

	void StartDeathCam();
	void StartObserver(Vector vecPosition, Vector vecViewAngle);

	void AddPoints(int score, bool bAllowNegativeScore);
	void AddPointsToTeam(int score, bool bAllowNegativeScore);
	bool AddPlayerItem(CBasePlayerItem* pItem);
	bool RemovePlayerItem(CBasePlayerItem* pItem);
	void DropPlayerItem(char* pszItemName);
	bool HasPlayerItem(CBasePlayerItem* pCheckItem);
	bool HasNamedPlayerItem(const char* pszItemName);
	bool HasWeapons();
	void SelectPrevItem(int iItem);
	void SelectNextItem(int iItem);
	void SelectLastItem();
	void SelectItem(const char* pstr);
	void ItemPreFrame();
	void ItemPostFrame();
	void GiveNamedItem(const char* szName);
	void EnableControl(bool fControl);

	int  GiveAmmo(int iAmount, char* szName, int iMax);
	void SendAmmoUpdate();

	void WaterMove();
	void EXPORT PlayerDeathThink();
	void PlayerUse();

	void CheckSuitUpdate();
	void SetSuitUpdate(char* name, int fgroup, int iNoRepeat);
	void UpdateGeigerCounter();
	void CheckTimeBasedDamage();

	bool FBecomeProne();
	void BarnacleVictimBitten(entvars_t* pevBarnacle);
	void BarnacleVictimReleased();
	static int GetAmmoIndex(const char* psz);
	int AmmoInventory(int iAmmoIndex);
	int Illumination();

	void ResetAutoaim();
	Vector GetAutoaimVector(float flDelta);
	Vector AutoaimDeflection(Vector& vecSrc, float flDist, float flDelta);

	void ForceClientDllUpdate();

	void DeathMessage(entvars_t* pevKiller);

	void SetCustomDecalFrames(int nFrames);
	int GetCustomDecalFrames();

	void TabulateAmmo();

	float m_flStartCharge;
	float m_flAmmoStartCharge;
	float m_flPlayAftershock;
	float m_flNextAmmoBurn;

	void InitStatusBar();
	void UpdateStatusBar();
	int m_izSBarState[static_cast<int>(SbarData::End)];
	float m_flNextSBarUpdateTime;
	float m_flStatusBarDisappearDelay;
	char m_SbarString0[SBAR_STRING_SIZE];
	char m_SbarString1[SBAR_STRING_SIZE];

	float m_flNextChatTime;
};

constexpr float AUTOAIM_2DEGREES = 0.0348994967025f;
constexpr float AUTOAIM_5DEGREES = 0.08715574274766f;
constexpr float AUTOAIM_8DEGREES = 0.1391731009601f;
constexpr float AUTOAIM_10DEGREES = 0.1736481776669f;

extern int	gmsgHudText;
extern bool gInitHUD;

#endif