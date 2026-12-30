//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: 64-bit safe VScript / Squirrel extension wrappers:
//          - Null-safe HSCRIPT validation (zero 32-bit pointer truncation)
//          - CBaseEntity I/O firing
//          - NetProps & ConVars safe accessors
//          - Trace helpers & Vector/Angle math
//          - ListenHooks bridge & persistent script scopes across transitions
//
//          Gated at runtime by ce_config.h: ce_vscript_safe_wrappers (bool)
//
//=============================================================================//

#ifndef HL2CE_CE_VSCRIPT_SAFE_H
#define HL2CE_CE_VSCRIPT_SAFE_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"
#include "vscript/ivscript.h"

#ifdef GAME_DLL
class CBaseEntity;
#endif

namespace hl2ce
{
namespace vscript
{

//-----------------------------------------------------------------------------
// 64-bit safe HSCRIPT validation (never casts HSCRIPT to 32-bit int/long)
//-----------------------------------------------------------------------------
inline bool IsValidHandle( HSCRIPT hScript )
{
	return ( hScript != NULL && hScript != INVALID_HSCRIPT );
}

inline uintp HandleToAddressId( HSCRIPT hScript )
{
	return IsValidHandle( hScript ) ? reinterpret_cast<uintp>( hScript ) : static_cast<uintp>( 0 );
}

#ifdef GAME_DLL
// Null-safe entity handle conversion (preserves full 64-bit pointer width)
CBaseEntity *SafeToEnt( HSCRIPT hEntity );
HSCRIPT SafeToHScript( CBaseEntity *pEntity );

// Registers all HL2:CE 64-bit safe VScript functions and persistent scope table
// into the active 2025 x64 Squirrel VM.
void RegisterSafeBindings( IScriptVM *pVM );

// Persistent scope storage (survives map/level transitions)
void SetPersistentString( const char *pszKey, const char *pszValue );
const char *GetPersistentString( const char *pszKey, const char *pszDefault = "" );
void SetPersistentFloat( const char *pszKey, float flValue );
float GetPersistentFloat( const char *pszKey, float flDefault = 0.0f );
void ClearPersistentScope();
#endif // GAME_DLL

} // namespace vscript
} // namespace hl2ce

#endif // HL2CE_CE_VSCRIPT_SAFE_H
