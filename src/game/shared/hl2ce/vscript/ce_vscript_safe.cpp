//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: 64-bit safe VScript / Squirrel extension wrappers and persistent
//          script scope across level transitions.
//
//          Gated at runtime by ce_config.h: ce_vscript_safe_wrappers (bool)
//
//=============================================================================//

#include "cbase.h"
#include "ce_vscript_safe.h"
#include "ce_config.h"

#ifdef GAME_DLL
#include "vscript_server.h"
#include "eventqueue.h"
#include "entitylist.h"
#include "datamap.h"
#include "convar.h"
#include "utldict.h"
#include "utlstring.h"
#include "tier1/strtools.h"
#include "mathlib/mathlib.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef GAME_DLL

namespace hl2ce
{
namespace vscript
{

//-----------------------------------------------------------------------------
// Persistent script scope storage across level transitions
//-----------------------------------------------------------------------------
static CUtlDict<CUtlString, int> s_PersistentStrings;
static CUtlDict<float, int>      s_PersistentFloats;

void SetPersistentString( const char *pszKey, const char *pszValue )
{
	if ( !pszKey || !pszKey[0] )
		return;

	const int idx = s_PersistentStrings.Find( pszKey );
	if ( idx != s_PersistentStrings.InvalidIndex() )
	{
		s_PersistentStrings[idx] = pszValue ? pszValue : "";
	}
	else
	{
		s_PersistentStrings.Insert( pszKey, CUtlString( pszValue ? pszValue : "" ) );
	}
}

const char *GetPersistentString( const char *pszKey, const char *pszDefault )
{
	if ( !pszKey || !pszKey[0] )
		return pszDefault ? pszDefault : "";

	const int idx = s_PersistentStrings.Find( pszKey );
	if ( idx != s_PersistentStrings.InvalidIndex() )
	{
		return s_PersistentStrings[idx].Get();
	}
	return pszDefault ? pszDefault : "";
}

void SetPersistentFloat( const char *pszKey, float flValue )
{
	if ( !pszKey || !pszKey[0] )
		return;

	const int idx = s_PersistentFloats.Find( pszKey );
	if ( idx != s_PersistentFloats.InvalidIndex() )
	{
		s_PersistentFloats[idx] = flValue;
	}
	else
	{
		s_PersistentFloats.Insert( pszKey, flValue );
	}
}

float GetPersistentFloat( const char *pszKey, float flDefault )
{
	if ( !pszKey || !pszKey[0] )
		return flDefault;

	const int idx = s_PersistentFloats.Find( pszKey );
	if ( idx != s_PersistentFloats.InvalidIndex() )
	{
		return s_PersistentFloats[idx];
	}
	return flDefault;
}

void ClearPersistentScope()
{
	s_PersistentStrings.Purge();
	s_PersistentFloats.Purge();
}

//-----------------------------------------------------------------------------
// 64-bit safe entity <-> HSCRIPT conversions
//-----------------------------------------------------------------------------
CBaseEntity *SafeToEnt( HSCRIPT hEntity )
{
	if ( !g_pScriptVM || !IsValidHandle( hEntity ) )
		return NULL;

	return ToEnt( hEntity );
}

HSCRIPT SafeToHScript( CBaseEntity *pEntity )
{
	if ( !g_pScriptVM || !pEntity )
		return NULL;

	return ToHScript( pEntity );
}

//-----------------------------------------------------------------------------
// Datamap field lookup helper (x64-safe intp offset)
//-----------------------------------------------------------------------------
static const typedescription_t *FindDatamapField( CBaseEntity *pEntity, const char *pszPropName )
{
	if ( !pEntity || !pszPropName || !pszPropName[0] )
		return NULL;

	for ( datamap_t *pMap = pEntity->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
	{
		for ( int i = 0; i < pMap->dataNumFields; ++i )
		{
			const typedescription_t &field = pMap->dataDesc[i];
			if ( ( field.fieldName && !V_stricmp( field.fieldName, pszPropName ) ) ||
				 ( field.externalName && !V_stricmp( field.externalName, pszPropName ) ) )
			{
				return &field;
			}
		}
	}
	return NULL;
}

//=============================================================================
// Squirrel-exposed 64-bit safe wrapper functions
//=============================================================================
static bool Script_CE_IsValidHandle( HSCRIPT hScript )
{
	return IsValidHandle( hScript );
}

static bool Script_CE_IsValidEnt( HSCRIPT hEntity )
{
	return ( SafeToEnt( hEntity ) != NULL );
}

static bool Script_CE_FireEntityIO( HSCRIPT hTarget, const char *pszInput, const char *pszParam, float flDelay, HSCRIPT hActivator, HSCRIPT hCaller )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return false;

	CBaseEntity *pTarget = SafeToEnt( hTarget );
	if ( !pTarget || !pszInput || !pszInput[0] )
		return false;

	variant_t val;
	val.SetString( AllocPooledString( pszParam ? pszParam : "" ) );
	g_EventQueue.AddEvent( pTarget, pszInput, val, MAX( flDelay, 0.0f ), SafeToEnt( hActivator ), SafeToEnt( hCaller ) );
	return true;
}

static bool Script_CE_FireEntityIOByName( const char *pszTarget, const char *pszInput, const char *pszParam, float flDelay, HSCRIPT hActivator, HSCRIPT hCaller )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return false;

	if ( !pszTarget || !pszTarget[0] || !pszInput || !pszInput[0] )
		return false;

	variant_t val;
	val.SetString( AllocPooledString( pszParam ? pszParam : "" ) );
	g_EventQueue.AddEvent( pszTarget, pszInput, val, MAX( flDelay, 0.0f ), SafeToEnt( hActivator ), SafeToEnt( hCaller ) );
	return true;
}

// NetProps / Datamap safe accessors
static int Script_CE_GetPropInt( HSCRIPT hEntity, const char *pszProp )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return 0;

	CBaseEntity *pEnt = SafeToEnt( hEntity );
	const typedescription_t *pField = FindDatamapField( pEnt, pszProp );
	if ( !pField )
		return 0;

	const char *pPtr = reinterpret_cast<const char *>( pEnt ) + static_cast<intp>( pField->fieldOffset[TD_OFFSET_NORMAL] );
	switch ( pField->fieldType )
	{
	case FIELD_INTEGER:
	case FIELD_TICK:
		return *reinterpret_cast<const int *>( pPtr );
	case FIELD_SHORT:
		return static_cast<int>( *reinterpret_cast<const short *>( pPtr ) );
	case FIELD_CHARACTER:
		return static_cast<int>( *reinterpret_cast<const char *>( pPtr ) );
	case FIELD_BOOLEAN:
		return ( *reinterpret_cast<const bool *>( pPtr ) ) ? 1 : 0;
	default:
		return 0;
	}
}

static bool Script_CE_SetPropInt( HSCRIPT hEntity, const char *pszProp, int nValue )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return false;

	CBaseEntity *pEnt = SafeToEnt( hEntity );
	const typedescription_t *pField = FindDatamapField( pEnt, pszProp );
	if ( !pField )
		return false;

	char *pPtr = reinterpret_cast<char *>( pEnt ) + static_cast<intp>( pField->fieldOffset[TD_OFFSET_NORMAL] );
	switch ( pField->fieldType )
	{
	case FIELD_INTEGER:
	case FIELD_TICK:
		*reinterpret_cast<int *>( pPtr ) = nValue;
		return true;
	case FIELD_SHORT:
		*reinterpret_cast<short *>( pPtr ) = static_cast<short>( nValue );
		return true;
	case FIELD_CHARACTER:
		*reinterpret_cast<char *>( pPtr ) = static_cast<char>( nValue );
		return true;
	case FIELD_BOOLEAN:
		*reinterpret_cast<bool *>( pPtr ) = ( nValue != 0 );
		return true;
	default:
		return false;
	}
}

static float Script_CE_GetPropFloat( HSCRIPT hEntity, const char *pszProp )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return 0.0f;

	CBaseEntity *pEnt = SafeToEnt( hEntity );
	const typedescription_t *pField = FindDatamapField( pEnt, pszProp );
	if ( !pField )
		return 0.0f;

	if ( pField->fieldType == FIELD_FLOAT || pField->fieldType == FIELD_TIME )
	{
		const char *pPtr = reinterpret_cast<const char *>( pEnt ) + static_cast<intp>( pField->fieldOffset[TD_OFFSET_NORMAL] );
		return *reinterpret_cast<const float *>( pPtr );
	}
	return 0.0f;
}

static bool Script_CE_SetPropFloat( HSCRIPT hEntity, const char *pszProp, float flValue )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return false;

	CBaseEntity *pEnt = SafeToEnt( hEntity );
	const typedescription_t *pField = FindDatamapField( pEnt, pszProp );
	if ( !pField )
		return false;

	if ( pField->fieldType == FIELD_FLOAT || pField->fieldType == FIELD_TIME )
	{
		char *pPtr = reinterpret_cast<char *>( pEnt ) + static_cast<intp>( pField->fieldOffset[TD_OFFSET_NORMAL] );
		*reinterpret_cast<float *>( pPtr ) = flValue;
		return true;
	}
	return false;
}

static const char *Script_CE_GetPropString( HSCRIPT hEntity, const char *pszProp )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return "";

	CBaseEntity *pEnt = SafeToEnt( hEntity );
	const typedescription_t *pField = FindDatamapField( pEnt, pszProp );
	if ( !pField )
		return "";

	if ( pField->fieldType == FIELD_STRING || pField->fieldType == FIELD_MODELNAME || pField->fieldType == FIELD_SOUNDNAME )
	{
		const char *pPtr = reinterpret_cast<const char *>( pEnt ) + static_cast<intp>( pField->fieldOffset[TD_OFFSET_NORMAL] );
		const string_t isz = *reinterpret_cast<const string_t *>( pPtr );
		return ( isz != NULL_STRING ) ? STRING( isz ) : "";
	}
	return "";
}

// ConVars safe accessors
static float Script_CE_GetConVarFloat( const char *pszName )
{
	if ( !GetConfig().UseVScriptSafeWrappers() || !pszName || !pszName[0] )
		return 0.0f;

	ConVarRef ref( pszName );
	return ref.IsValid() ? ref.GetFloat() : 0.0f;
}

static int Script_CE_GetConVarInt( const char *pszName )
{
	if ( !GetConfig().UseVScriptSafeWrappers() || !pszName || !pszName[0] )
		return 0;

	ConVarRef ref( pszName );
	return ref.IsValid() ? ref.GetInt() : 0;
}

static const char *Script_CE_GetConVarString( const char *pszName )
{
	if ( !GetConfig().UseVScriptSafeWrappers() || !pszName || !pszName[0] )
		return "";

	ConVarRef ref( pszName );
	return ref.IsValid() ? ref.GetString() : "";
}

// Trace helpers
static float Script_CE_TraceLineFraction( const Vector &vStart, const Vector &vEnd, int nMask, HSCRIPT hIgnore )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return 1.0f;

	trace_t tr;
	UTIL_TraceLine( vStart, vEnd, static_cast<unsigned int>( nMask ), SafeToEnt( hIgnore ), COLLISION_GROUP_NONE, &tr );
	return tr.fraction;
}

static const Vector &Script_CE_TraceLineHitPos( const Vector &vStart, const Vector &vEnd, int nMask, HSCRIPT hIgnore )
{
	static Vector s_vecHitPos;
	s_vecHitPos = vEnd;

	if ( GetConfig().UseVScriptSafeWrappers() )
	{
		trace_t tr;
		UTIL_TraceLine( vStart, vEnd, static_cast<unsigned int>( nMask ), SafeToEnt( hIgnore ), COLLISION_GROUP_NONE, &tr );
		s_vecHitPos = tr.endpos;
	}
	return s_vecHitPos;
}

static HSCRIPT Script_CE_TraceLineHitEnt( const Vector &vStart, const Vector &vEnd, int nMask, HSCRIPT hIgnore )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return NULL;

	trace_t tr;
	UTIL_TraceLine( vStart, vEnd, static_cast<unsigned int>( nMask ), SafeToEnt( hIgnore ), COLLISION_GROUP_NONE, &tr );
	return SafeToHScript( tr.m_pEnt );
}

// Vector / Angle math helpers
static const Vector &Script_CE_AngleForward( const QAngle &ang )
{
	static Vector s_vecFwd;
	AngleVectors( ang, &s_vecFwd );
	return s_vecFwd;
}

static const Vector &Script_CE_AngleRight( const QAngle &ang )
{
	static Vector s_vecRight;
	AngleVectors( ang, NULL, &s_vecRight, NULL );
	return s_vecRight;
}

static const Vector &Script_CE_AngleUp( const QAngle &ang )
{
	static Vector s_vecUp;
	AngleVectors( ang, NULL, NULL, &s_vecUp );
	return s_vecUp;
}

static const QAngle &Script_CE_VectorToAngles( const Vector &vecDir )
{
	static QAngle s_angResult;
	VectorAngles( vecDir, s_angResult );
	return s_angResult;
}

static const Vector &Script_CE_VectorLerp( const Vector &vecA, const Vector &vecB, float flFrac )
{
	static Vector s_vecOut;
	VectorLerp( vecA, vecB, flFrac, s_vecOut );
	return s_vecOut;
}

static float Script_CE_ClampFloat( float flVal, float flMin, float flMax )
{
	return clamp( flVal, flMin, flMax );
}

// ListenHooks safe wrappers
static void Script_CE_ListenHook( const char *pszHookName )
{
	if ( !GetConfig().UseVScriptSafeWrappers() || !pszHookName || !pszHookName[0] )
		return;

	g_VScriptGameEventListener.ListenForScriptHook( pszHookName );
}

static bool Script_CE_FireScriptHook( const char *pszHookName, HSCRIPT hParams )
{
	if ( !GetConfig().UseVScriptSafeWrappers() || !pszHookName || !pszHookName[0] )
		return false;

	return RunScriptHook( pszHookName, hParams );
}

// Persistent script scope wrappers
static void Script_CE_SetPersistentString( const char *pszKey, const char *pszValue )
{
	if ( GetConfig().UseVScriptSafeWrappers() )
		SetPersistentString( pszKey, pszValue );
}

static const char *Script_CE_GetPersistentString( const char *pszKey, const char *pszDefault )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return pszDefault ? pszDefault : "";
	return GetPersistentString( pszKey, pszDefault );
}

static void Script_CE_SetPersistentFloat( const char *pszKey, float flValue )
{
	if ( GetConfig().UseVScriptSafeWrappers() )
		SetPersistentFloat( pszKey, flValue );
}

static float Script_CE_GetPersistentFloat( const char *pszKey, float flDefault )
{
	if ( !GetConfig().UseVScriptSafeWrappers() )
		return flDefault;
	return GetPersistentFloat( pszKey, flDefault );
}

static void Script_CE_ClearPersistentScope()
{
	if ( GetConfig().UseVScriptSafeWrappers() )
		ClearPersistentScope();
}

//-----------------------------------------------------------------------------
// Purpose: Register all HL2:CE 64-bit safe VScript bindings into the VM
//-----------------------------------------------------------------------------
void RegisterSafeBindings( IScriptVM *pVM )
{
	if ( !pVM || !GetConfig().UseVScriptSafeWrappers() )
		return;

	// Null-safe HSCRIPT validation
	ScriptRegisterFunctionNamed( pVM, Script_CE_IsValidHandle, "CE_IsValidHandle", "Returns true if the HSCRIPT handle is non-null and valid." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_IsValidEnt, "CE_IsValidEnt", "Null-safe x64 check returning true if an HSCRIPT resolves to a live CBaseEntity." );

	// Entity I/O
	ScriptRegisterFunctionNamed( pVM, Script_CE_FireEntityIO, "CE_FireEntityIO", "Safely fire an entity input by HSCRIPT handle." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_FireEntityIOByName, "CE_FireEntityIOByName", "Safely fire an entity input by targetname." );

	// NetProps / Datamap safe accessors
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetPropInt, "CE_GetPropInt", "Read an integer/bool datamap property from an entity handle." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_SetPropInt, "CE_SetPropInt", "Write an integer/bool datamap property on an entity handle." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetPropFloat, "CE_GetPropFloat", "Read a float datamap property from an entity handle." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_SetPropFloat, "CE_SetPropFloat", "Write a float datamap property on an entity handle." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetPropString, "CE_GetPropString", "Read a string datamap property from an entity handle." );

	// ConVars
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetConVarFloat, "CE_GetConVarFloat", "Safely read a ConVar float value." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetConVarInt, "CE_GetConVarInt", "Safely read a ConVar int value." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetConVarString, "CE_GetConVarString", "Safely read a ConVar string value." );

	// Traces
	ScriptRegisterFunctionNamed( pVM, Script_CE_TraceLineFraction, "CE_TraceLineFraction", "Trace a line and return hit fraction." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_TraceLineHitPos, "CE_TraceLineHitPos", "Trace a line and return hit end position." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_TraceLineHitEnt, "CE_TraceLineHitEnt", "Trace a line and return hit entity HSCRIPT (or null)." );

	// Vector / Angle math
	ScriptRegisterFunctionNamed( pVM, Script_CE_AngleForward, "CE_AngleForward", "Convert QAngle to forward unit Vector." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_AngleRight, "CE_AngleRight", "Convert QAngle to right unit Vector." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_AngleUp, "CE_AngleUp", "Convert QAngle to up unit Vector." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_VectorToAngles, "CE_VectorToAngles", "Convert direction Vector to QAngle." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_VectorLerp, "CE_VectorLerp", "Linearly interpolate between two Vectors." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_ClampFloat, "CE_ClampFloat", "Clamp a float between min and max." );

	// ListenHooks
	ScriptRegisterFunctionNamed( pVM, Script_CE_ListenHook, "CE_ListenHook", "Register a script hook listener name." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_FireScriptHook, "CE_FireScriptHook", "Fire a script hook with parameter table." );

	// Persistent script scope across level transitions
	ScriptRegisterFunctionNamed( pVM, Script_CE_SetPersistentString, "CE_SetPersistentString", "Store a persistent string across level transitions." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetPersistentString, "CE_GetPersistentString", "Retrieve a persistent string across level transitions." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_SetPersistentFloat, "CE_SetPersistentFloat", "Store a persistent float across level transitions." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_GetPersistentFloat, "CE_GetPersistentFloat", "Retrieve a persistent float across level transitions." );
	ScriptRegisterFunctionNamed( pVM, Script_CE_ClearPersistentScope, "CE_ClearPersistentScope", "Clear all HL2:CE persistent script values." );

	// Hydrate CE_Persistent table in the Squirrel root scope from surviving transition data
	ScriptVariant_t hPersistentTable;
	pVM->CreateTable( hPersistentTable );
	HSCRIPT hTable = ( hPersistentTable.GetType() == FIELD_HSCRIPT ) ? static_cast<HSCRIPT>( hPersistentTable ) : NULL;
	if ( IsValidHandle( hTable ) )
	{
		for ( int i = s_PersistentStrings.First(); i != s_PersistentStrings.InvalidIndex(); i = s_PersistentStrings.Next( i ) )
		{
			pVM->SetValue( hTable, s_PersistentStrings.GetElementName( i ), s_PersistentStrings[i].Get() );
		}
		for ( int i = s_PersistentFloats.First(); i != s_PersistentFloats.InvalidIndex(); i = s_PersistentFloats.Next( i ) )
		{
			pVM->SetValue( hTable, s_PersistentFloats.GetElementName( i ), s_PersistentFloats[i] );
		}
		pVM->SetValue( "CE_Persistent", hPersistentTable );
		pVM->ReleaseValue( hPersistentTable );
	}

	DevMsg( "[HL2:CE] Registered 64-bit safe VScript bindings (%d persistent strings, %d persistent floats).\n",
		s_PersistentStrings.Count(), s_PersistentFloats.Count() );
}

} // namespace vscript
} // namespace hl2ce

#endif // GAME_DLL
