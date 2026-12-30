//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Shared helpers for Mapbase Weapon, Attachment/Muzzle Dlight, Suit,
//          and Movement fixes, all gated by ce_config.h runtime toggles.
//
//=============================================================================//

#include "cbase.h"
#include "ce_weapons_movement.h"
#include "ce_config.h"
#include "convar.h"

#ifdef CLIENT_DLL
#include "c_baseanimating.h"
#include "dlight.h"
#include "iefx.h"
#include "c_baseplayer.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// Tunable movement polish ConVars (active only when ce_movement_polish = 1)
//-----------------------------------------------------------------------------
static ConVar ce_air_speed_cap( "ce_air_speed_cap", "30.0", FCVAR_REPLICATED,
	"HL2:CE tunable air-accelerate wishspeed cap (stock HL2 = 30.0)." );
static ConVar ce_crouch_speed_multiplier( "ce_crouch_speed_multiplier", "0.333333", FCVAR_REPLICATED,
	"HL2:CE crouch movement speed multiplier (stock HL2 = 0.333333)." );
static ConVar ce_ladder_dismount_speed( "ce_ladder_dismount_speed", "200.0", FCVAR_REPLICATED,
	"HL2:CE clean ladder jump/dismount push speed." );

namespace hl2ce
{

//-----------------------------------------------------------------------------
// 1. Muzzle / Tracer attachment & NPC gunfire dlight origin fixes
//-----------------------------------------------------------------------------
#ifdef CLIENT_DLL

int ResolveMuzzleAttachmentIndex( C_BaseAnimating *pAnimating, int nFallbackAttachment )
{
	if ( !pAnimating )
		return nFallbackAttachment;

	if ( !GetConfig().FixMuzzleDlightOrigin() )
		return nFallbackAttachment;

	// Prefer explicit named muzzle attachments on viewmodels and worldmodels
	int nNamed = pAnimating->LookupAttachment( "muzzle" );
	if ( nNamed > 0 )
		return nNamed;

	nNamed = pAnimating->LookupAttachment( "muzzle_flash" );
	if ( nNamed > 0 )
		return nNamed;

	return nFallbackAttachment;
}

bool ResolveMuzzleDlightOrigin( C_BaseAnimating *pAnimating, int nAttachment, Vector &vecOutOrigin, int &nOutLightKey )
{
	if ( !pAnimating )
		return false;

	const int nEntIndex = pAnimating->entindex();
	nOutLightKey = LIGHT_INDEX_MUZZLEFLASH + nEntIndex;

	QAngle dummyAngles;
	Vector vAttachOrigin = vec3_origin;
	const bool bGotAttachment = ( nAttachment > 0 ) && pAnimating->GetAttachment( nAttachment, vAttachOrigin, dummyAngles );

	if ( !GetConfig().FixMuzzleDlightOrigin() )
	{
		if ( !bGotAttachment )
			return false;
		vecOutOrigin = vAttachOrigin;
		return true;
	}

	// Guard against uninitialized/world-origin (0,0,0) attachment transforms or
	// NPC worldmodel muzzle flashes accidentally snapping onto the local player's origin.
	C_BasePlayer *pLocalPlayer = C_BasePlayer::GetLocalPlayer();
	const bool bIsLocalViewModel = ( pLocalPlayer && ( pAnimating == pLocalPlayer->GetViewModel() || pAnimating == pLocalPlayer ) );

	if ( !bGotAttachment || !vAttachOrigin.IsValid() || vAttachOrigin.LengthSqr() < 1.0f )
	{
		vAttachOrigin = pAnimating->WorldSpaceCenter();
	}
	else if ( !bIsLocalViewModel && pLocalPlayer )
	{
		// If an NPC weapon's attachment transform resolved right onto the local player's
		// eye/origin while the NPC itself is far away, fall back to the NPC/weapon world origin.
		const float flDistAttachToPlayerSqr = ( vAttachOrigin - pLocalPlayer->GetAbsOrigin() ).LengthSqr();
		const float flDistEntToPlayerSqr    = ( pAnimating->GetAbsOrigin() - pLocalPlayer->GetAbsOrigin() ).LengthSqr();
		if ( flDistAttachToPlayerSqr < ( 24.0f * 24.0f ) && flDistEntToPlayerSqr > ( 96.0f * 96.0f ) )
		{
			vAttachOrigin = pAnimating->WorldSpaceCenter();
		}
	}

	// Ensure NPC elights never collide with the local player's viewmodel elight slot (index 1)
	if ( !bIsLocalViewModel && nEntIndex <= 1 )
	{
		nOutLightKey = LIGHT_INDEX_MUZZLEFLASH + MAX_EDICTS + ( static_cast<int>( reinterpret_cast<intp>( pAnimating ) & 0xFF ) );
	}

	vecOutOrigin = vAttachOrigin;
	return vecOutOrigin.IsValid();
}

#endif // CLIENT_DLL

//-----------------------------------------------------------------------------
// 2. Reload interrupts, crossbow zoom-cancel, and weapon switch lag fixes
//-----------------------------------------------------------------------------
bool ShouldFixReloadInterrupts()
{
	return GetConfig().FixReloadInterrupts();
}

bool ShouldAllowShotgunReloadInterrupt( int nClip, int nMinClip )
{
	if ( !GetConfig().FixReloadInterrupts() )
		return false;

	return ( nClip >= nMinClip );
}

bool ShouldCancelCrossbowZoom( bool bInZoom )
{
	return bInZoom && GetConfig().FixReloadInterrupts();
}

//-----------------------------------------------------------------------------
// 3. Weapon parity rules
//-----------------------------------------------------------------------------
bool UseMapbaseWeaponParity()
{
	return ( GetConfig().GetWeaponParityMode() >= MODE_STANDARD );
}

int ComputeParityAmmoPickup( int nCurrentAmmo, int nRequestedAdd, int nMaxCarry )
{
	if ( nRequestedAdd <= 0 || nMaxCarry <= 0 )
		return 0;

	if ( nCurrentAmmo >= nMaxCarry )
		return 0;

	const int nRoom = nMaxCarry - nCurrentAmmo;
	return MIN( nRequestedAdd, nRoom );
}

//-----------------------------------------------------------------------------
// 4. Suit / AUX / Flashlight separation
//-----------------------------------------------------------------------------
bool UseLegacyUnifiedAuxFlashlight()
{
	// 0 = Stock unified AUX (legacy = true)
	// 1 = EP2 separated flashlight (legacy = false)
	return ( GetConfig().GetSuitAuxMode() == MODE_OFF );
}

//-----------------------------------------------------------------------------
// 5. Movement polish
//-----------------------------------------------------------------------------
bool UseMovementPolish()
{
	return GetConfig().UseMovementPolish();
}

float GetTunableAirSpeedCap( float flStockCap )
{
	if ( !GetConfig().UseMovementPolish() )
		return flStockCap;

	const float flCap = ce_air_speed_cap.GetFloat();
	return clamp( flCap, 10.0f, 320.0f );
}

float GetCrouchSpeedMultiplier()
{
	if ( !GetConfig().UseMovementPolish() )
		return 0.33333333f;

	return clamp( ce_crouch_speed_multiplier.GetFloat(), 0.1f, 1.0f );
}

void ComputeCleanLadderDismountVelocity( const Vector &vecForward, const Vector &vecLadderNormal, Vector &vecOutVelocity )
{
	const float flPush = clamp( ce_ladder_dismount_speed.GetFloat(), 80.0f, 400.0f );
	Vector vecDir = vecLadderNormal;
	vecDir.z = 0.0f;

	if ( vecDir.LengthSqr() < 0.001f )
	{
		vecDir = vecForward;
		vecDir.z = 0.0f;
	}

	if ( vecDir.LengthSqr() > 0.001f )
	{
		VectorNormalize( vecDir );
		vecOutVelocity = vecDir * flPush;
	}
}

void SanitizeDuckHullOrigin( const Vector &vecOldOrigin, Vector &vecNewOrigin, float flMaxVerticalDelta )
{
	if ( !GetConfig().UseMovementPolish() )
		return;

	if ( !vecNewOrigin.IsValid() )
	{
		vecNewOrigin = vecOldOrigin;
		return;
	}

	const float flDeltaZ = vecNewOrigin.z - vecOldOrigin.z;
	if ( fabsf( flDeltaZ ) > flMaxVerticalDelta )
	{
		vecNewOrigin.z = vecOldOrigin.z + clamp( flDeltaZ, -flMaxVerticalDelta, flMaxVerticalDelta );
	}
}

} // namespace hl2ce
