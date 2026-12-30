//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Mapbase AI cleanup / Combine tactics, Rebel squad commands
//          (rally/formation, cover retention, doorway yielding), and
//          Custom NPC Loadouts.
//
//=============================================================================//

#include "cbase.h"
#include "ce_ai_tactics.h"
#include "ce_config.h"
#include "ai_basenpc.h"
#include "ai_squad.h"
#include "ai_memory.h"
#include "basecombatweapon.h"
#include "player.h"
#include "igamesystem.h"
#include "utlvector.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace hl2ce
{
namespace ai
{

//-----------------------------------------------------------------------------
// Sidecar registry for Custom NPC Loadouts (preserves stock .sav layout when
// HL2CE_SAVE_ABI_EXTENDED == 0 while still supporting all Hammer KeyValues).
//-----------------------------------------------------------------------------
struct CustomNPCLoadout_t
{
	EHANDLE  m_hNPC;
	int32    m_nArmor;
	int32    m_nMaxArmor;
	float    m_flDamageMult;
	string_t m_iszWeaponOverride;
	string_t m_iszDropAmmo;
	bool     m_bWeaponApplied;

	CustomNPCLoadout_t()
		: m_nArmor( 0 )
		, m_nMaxArmor( 0 )
		, m_flDamageMult( 1.0f )
		, m_iszWeaponOverride( NULL_STRING )
		, m_iszDropAmmo( NULL_STRING )
		, m_bWeaponApplied( false )
	{
	}
};

static CUtlVector<CustomNPCLoadout_t> s_CustomLoadouts;

class CCEAILoadoutGameSystem : public CAutoGameSystem
{
public:
	CCEAILoadoutGameSystem() : CAutoGameSystem( "HL2CE_AILoadoutSystem" ) {}

	virtual void LevelShutdownPostEntity() OVERRIDE
	{
		s_CustomLoadouts.Purge();
	}
};

static CCEAILoadoutGameSystem g_CEAILoadoutGameSystem;

static CustomNPCLoadout_t *FindLoadout( CBaseEntity *pEntity )
{
	if ( !pEntity )
		return NULL;

	for ( int i = s_CustomLoadouts.Count() - 1; i >= 0; --i )
	{
		CBaseEntity *pEntry = s_CustomLoadouts[i].m_hNPC.Get();
		if ( !pEntry )
		{
			s_CustomLoadouts.FastRemove( i );
			continue;
		}
		if ( pEntry == pEntity )
			return &s_CustomLoadouts[i];
	}
	return NULL;
}

static CustomNPCLoadout_t *FindOrCreateLoadout( CAI_BaseNPC *pNPC )
{
	if ( !pNPC )
		return NULL;

	CustomNPCLoadout_t *pExisting = FindLoadout( pNPC );
	if ( pExisting )
		return pExisting;

	const int idx = s_CustomLoadouts.AddToTail();
	s_CustomLoadouts[idx].m_hNPC = pNPC;
	return &s_CustomLoadouts[idx];
}

//-----------------------------------------------------------------------------
// Custom NPC Loadout Hammer KeyValue Handler
//   hl2ce_armor           (int)
//   hl2ce_weapon_override (string)
//   hl2ce_damage_mult     (float)
//   hl2ce_drop_ammo       (string)
//-----------------------------------------------------------------------------
bool HandleNPCKeyValue( CAI_BaseNPC *pNPC, const char *szKeyName, const char *szValue )
{
	if ( !pNPC || !szKeyName || !szValue )
		return false;

	if ( !GetConfig().UseNPCCustomLoadouts() )
		return false;

	if ( !V_stricmp( szKeyName, "hl2ce_armor" ) )
	{
		CustomNPCLoadout_t *pLoadout = FindOrCreateLoadout( pNPC );
		if ( pLoadout )
		{
			const int32 nArmor = MAX( atoi( szValue ), 0 );
			pLoadout->m_nArmor    = nArmor;
			pLoadout->m_nMaxArmor = nArmor;
		}
		return true;
	}

	if ( !V_stricmp( szKeyName, "hl2ce_weapon_override" ) )
	{
		CustomNPCLoadout_t *pLoadout = FindOrCreateLoadout( pNPC );
		if ( pLoadout )
		{
			pLoadout->m_iszWeaponOverride = AllocPooledString( szValue );
			pLoadout->m_bWeaponApplied    = false;
		}
		return true;
	}

	if ( !V_stricmp( szKeyName, "hl2ce_damage_mult" ) )
	{
		CustomNPCLoadout_t *pLoadout = FindOrCreateLoadout( pNPC );
		if ( pLoadout )
		{
			pLoadout->m_flDamageMult = clamp( static_cast<float>( atof( szValue ) ), 0.05f, 10.0f );
		}
		return true;
	}

	if ( !V_stricmp( szKeyName, "hl2ce_drop_ammo" ) )
	{
		CustomNPCLoadout_t *pLoadout = FindOrCreateLoadout( pNPC );
		if ( pLoadout )
		{
			pLoadout->m_iszDropAmmo = AllocPooledString( szValue );
		}
		return true;
	}

	return false;
}

void ApplyCustomLoadoutOnActivate( CAI_BaseNPC *pNPC )
{
	if ( !pNPC || !GetConfig().UseNPCCustomLoadouts() )
		return;

	CustomNPCLoadout_t *pLoadout = FindLoadout( pNPC );
	if ( !pLoadout || pLoadout->m_bWeaponApplied || pLoadout->m_iszWeaponOverride == NULL_STRING )
		return;

	pLoadout->m_bWeaponApplied = true;
	const char *pszWeaponClass = STRING( pLoadout->m_iszWeaponOverride );
	if ( !pszWeaponClass || !pszWeaponClass[0] )
		return;

	CBaseCombatWeapon *pOldWeapon = pNPC->GetActiveWeapon();
	if ( pOldWeapon && !FClassnameIs( pOldWeapon, pszWeaponClass ) )
	{
		pNPC->Weapon_Drop( pOldWeapon );
		UTIL_Remove( pOldWeapon );
	}

	if ( !pNPC->GetActiveWeapon() )
	{
		pNPC->GiveWeapon( AllocPooledString( pszWeaponClass ) );
	}
}

void ApplyCustomLoadoutIncomingDamage( CAI_BaseNPC *pNPC, CTakeDamageInfo &info )
{
	if ( !pNPC || !GetConfig().UseNPCCustomLoadouts() )
		return;

	// Scale outgoing damage if attacker has a custom damage multiplier
	ApplyCustomLoadoutOutgoingDamage( info.GetAttacker(), info );

	CustomNPCLoadout_t *pLoadout = FindLoadout( pNPC );
	if ( !pLoadout || pLoadout->m_nArmor <= 0 )
		return;

	// Armor absorbs 65% of bullet/slash/club/blast damage up to remaining armor pool
	const int nDmgType = info.GetDamageType();
	if ( ( nDmgType & ( DMG_FALL | DMG_DROWN | DMG_POISON | DMG_RADIATION ) ) != 0 )
		return;

	const float flDamage = info.GetDamage();
	if ( flDamage <= 0.0f )
		return;

	const float flAbsorb = MIN( flDamage * 0.65f, static_cast<float>( pLoadout->m_nArmor ) );
	pLoadout->m_nArmor = MAX( pLoadout->m_nArmor - static_cast<int32>( ceilf( flAbsorb ) ), 0 );
	info.SetDamage( MAX( flDamage - flAbsorb, 1.0f ) );
}

void ApplyCustomLoadoutOutgoingDamage( CBaseEntity *pAttacker, CTakeDamageInfo &info )
{
	if ( !pAttacker || !GetConfig().UseNPCCustomLoadouts() )
		return;

	CustomNPCLoadout_t *pAttackerLoadout = FindLoadout( pAttacker );
	if ( pAttackerLoadout && fabsf( pAttackerLoadout->m_flDamageMult - 1.0f ) > 0.001f )
	{
		info.ScaleDamage( pAttackerLoadout->m_flDamageMult );
	}
}

void HandleCustomLoadoutDeath( CAI_BaseNPC *pNPC )
{
	if ( !pNPC )
		return;

	CustomNPCLoadout_t *pLoadout = FindLoadout( pNPC );
	if ( !pLoadout )
		return;

	if ( GetConfig().UseNPCCustomLoadouts() && pLoadout->m_iszDropAmmo != NULL_STRING )
	{
		const char *pszAmmoClass = STRING( pLoadout->m_iszDropAmmo );
		if ( pszAmmoClass && pszAmmoClass[0] )
		{
			CBaseEntity *pDrop = CreateEntityByName( pszAmmoClass );
			if ( pDrop )
			{
				pDrop->SetAbsOrigin( pNPC->WorldSpaceCenter() );
				pDrop->SetAbsAngles( pNPC->GetAbsAngles() );
				DispatchSpawn( pDrop );
			}
		}
	}

	// Remove entry once NPC is dead
	for ( int i = s_CustomLoadouts.Count() - 1; i >= 0; --i )
	{
		if ( s_CustomLoadouts[i].m_hNPC.Get() == pNPC )
		{
			s_CustomLoadouts.FastRemove( i );
			break;
		}
	}
}

int32 GetNPCArmor( CBaseEntity *pEntity )
{
	CustomNPCLoadout_t *pLoadout = FindLoadout( pEntity );
	return pLoadout ? pLoadout->m_nArmor : 0;
}

//-----------------------------------------------------------------------------
// Mapbase AI Cleanup & Combine Tactics
//-----------------------------------------------------------------------------
bool UseMapbaseCombineTactics()
{
	return ( GetConfig().GetAICombineTacticsMode() >= MODE_STANDARD );
}

void CleanupDeadNPCState( CAI_BaseNPC *pNPC )
{
	if ( !pNPC || !UseMapbaseCombineTactics() )
		return;

	// Cleanly vacate squad slot so surviving Combine/NPC squadmates immediately
	// re-acquire tactical attack/flank slots instead of stalling on a dying member.
	pNPC->VacateStrategySlot();
	pNPC->SetEnemy( NULL );
}

//-----------------------------------------------------------------------------
// Rebel Squad Commands (rally/formation, cover retention, doorway yielding)
//-----------------------------------------------------------------------------
bool UseMapbaseRebelCommands()
{
	return ( GetConfig().GetAIRebelCommandsMode() >= MODE_STANDARD );
}

bool ShouldRebelYieldDoorway( CAI_BaseNPC *pCompanion, CBasePlayer *pPlayer )
{
	if ( !pCompanion || !pPlayer || !UseMapbaseRebelCommands() )
		return false;

	if ( pCompanion->IsInAScript() )
		return false;

	const Vector vecToCompanion = pCompanion->GetAbsOrigin() - pPlayer->GetAbsOrigin();
	const float flDistSqr = vecToCompanion.LengthSqr();
	if ( flDistSqr > ( 72.0f * 72.0f ) || flDistSqr < 1.0f )
		return false;

	// Check if player is moving directly toward the companion
	Vector vecPlayerVel = pPlayer->GetAbsVelocity();
	vecPlayerVel.z = 0.0f;
	if ( vecPlayerVel.LengthSqr() < ( 30.0f * 30.0f ) )
		return false;

	Vector vecDirToComp = vecToCompanion;
	vecDirToComp.z = 0.0f;
	VectorNormalize( vecDirToComp );
	VectorNormalize( vecPlayerVel );

	return ( DotProduct( vecPlayerVel, vecDirToComp ) > 0.65f );
}

bool ShouldRebelRetainCover( CAI_BaseNPC *pCompanion )
{
	if ( !pCompanion || !UseMapbaseRebelCommands() )
		return false;

	// Retain cover when wounded (< 50% HP) and currently in cover with a live enemy
	if ( pCompanion->GetEnemy() && pCompanion->HasMemory( bits_MEMORY_INCOVER ) )
	{
		const int nMaxHP = MAX( pCompanion->GetMaxHealth(), 1 );
		if ( pCompanion->GetHealth() < ( nMaxHP / 2 ) )
		{
			return true;
		}
	}

	return false;
}

} // namespace ai
} // namespace hl2ce
