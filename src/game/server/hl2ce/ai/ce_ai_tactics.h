//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Mapbase AI cleanup / Combine tactics, Rebel squad commands
//          (rally/formation, cover retention, doorway yielding), and
//          Custom NPC Loadouts (hl2ce_armor, hl2ce_weapon_override,
//          hl2ce_damage_mult, hl2ce_drop_ammo).
//
//=============================================================================//

#ifndef HL2CE_CE_AI_TACTICS_H
#define HL2CE_CE_AI_TACTICS_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"

class CBaseEntity;
class CBasePlayer;
class CAI_BaseNPC;
class CTakeDamageInfo;

namespace hl2ce
{
namespace ai
{

//-----------------------------------------------------------------------------
// Custom NPC Loadouts (gated by ce_npc_custom_loadouts)
//-----------------------------------------------------------------------------
bool HandleNPCKeyValue( CAI_BaseNPC *pNPC, const char *szKeyName, const char *szValue );
void ApplyCustomLoadoutOnActivate( CAI_BaseNPC *pNPC );
void ApplyCustomLoadoutIncomingDamage( CAI_BaseNPC *pNPC, CTakeDamageInfo &info );
void ApplyCustomLoadoutOutgoingDamage( CBaseEntity *pAttacker, CTakeDamageInfo &info );
void HandleCustomLoadoutDeath( CAI_BaseNPC *pNPC );
int32 GetNPCArmor( CBaseEntity *pEntity );

//-----------------------------------------------------------------------------
// Mapbase AI Cleanup & Combine Tactics (gated by ce_ai_combine_tactics == 1)
//-----------------------------------------------------------------------------
bool UseMapbaseCombineTactics();
void CleanupDeadNPCState( CAI_BaseNPC *pNPC );

//-----------------------------------------------------------------------------
// Rebel Squad Commands (gated by ce_ai_rebel_commands == 1)
//-----------------------------------------------------------------------------
bool UseMapbaseRebelCommands();
bool ShouldRebelYieldDoorway( CAI_BaseNPC *pCompanion, CBasePlayer *pPlayer );
bool ShouldRebelRetainCover( CAI_BaseNPC *pCompanion );

} // namespace ai
} // namespace hl2ce

#endif // HL2CE_CE_AI_TACTICS_H
