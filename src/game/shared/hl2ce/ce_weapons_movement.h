//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Shared helpers for Mapbase Weapon, Attachment/Muzzle Dlight, Suit,
//          and Movement fixes, all gated by ce_config.h runtime toggles.
//
//=============================================================================//

#ifndef HL2CE_CE_WEAPONS_MOVEMENT_H
#define HL2CE_CE_WEAPONS_MOVEMENT_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"
#include "mathlib/vector.h"

#ifdef CLIENT_DLL
class C_BaseAnimating;
#endif

namespace hl2ce
{

//-----------------------------------------------------------------------------
// 1. Muzzle / Tracer attachment & NPC gunfire dlight origin fixes
//    Gated by: ce_fix_muzzle_dlight_origin (bool)
//-----------------------------------------------------------------------------
#ifdef CLIENT_DLL
int ResolveMuzzleAttachmentIndex( C_BaseAnimating *pAnimating, int nFallbackAttachment = 1 );
bool ResolveMuzzleDlightOrigin( C_BaseAnimating *pAnimating, int nAttachment, Vector &vecOutOrigin, int &nOutLightKey );
#endif

//-----------------------------------------------------------------------------
// 2. Reload interrupts, crossbow zoom-cancel, and weapon switch lag fixes
//    Gated by: ce_fix_reload_interrupts (bool)
//-----------------------------------------------------------------------------
bool ShouldFixReloadInterrupts();
bool ShouldAllowShotgunReloadInterrupt( int nClip, int nMinClip );
bool ShouldCancelCrossbowZoom( bool bInZoom );

//-----------------------------------------------------------------------------
// 3. Weapon parity rules (sprint/iron-sight rules, ammo pickup caps)
//    Gated by: ce_weapon_parity_mode (0 = Stock, 1 = Mapbase)
//-----------------------------------------------------------------------------
bool UseMapbaseWeaponParity();
int ComputeParityAmmoPickup( int nCurrentAmmo, int nRequestedAdd, int nMaxCarry );

//-----------------------------------------------------------------------------
// 4. Suit / AUX / Flashlight separation
//    Gated by: ce_suit_aux_mode (0 = Stock unified AUX, 1 = EP2 separated)
//-----------------------------------------------------------------------------
bool UseLegacyUnifiedAuxFlashlight();

//-----------------------------------------------------------------------------
// 5. Movement polish (duck-hull transitions, tunable air-accel cap, ladders)
//    Gated by: ce_movement_polish (bool)
//-----------------------------------------------------------------------------
bool UseMovementPolish();
float GetTunableAirSpeedCap( float flStockCap );
float GetCrouchSpeedMultiplier();
void ComputeCleanLadderDismountVelocity( const Vector &vecForward, const Vector &vecLadderNormal, Vector &vecOutVelocity );
void SanitizeDuckHullOrigin( const Vector &vecOldOrigin, Vector &vecNewOrigin, float flMaxVerticalDelta );

} // namespace hl2ce

#endif // HL2CE_CE_WEAPONS_MOVEMENT_H
