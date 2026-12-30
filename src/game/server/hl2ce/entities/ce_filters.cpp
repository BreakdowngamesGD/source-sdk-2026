//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Extended Filter Suite ported from Mapbase reference:
//          - filter_activator_keyvalue (with filter_activator_keyfield alias)
//          - filter_activator_model
//          - filter_activator_flag
//
//          Note: filter_damage_type, filter_enemy, and expanded filter_multi
//          are wired via surgical #ifdef HL2CE hooks in filters.cpp.
//
//          Gated at runtime by ce_config.h: ce_filters_extended (bool)
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"
#include "filters.h"
#include "baseanimating.h"
#include "datamap.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace
{

//-----------------------------------------------------------------------------
// Purpose: Case-insensitive wildcard matcher supporting '*' wildcards
//-----------------------------------------------------------------------------
bool WildcardMatch( const char *pszPattern, const char *pszText )
{
	if ( !pszPattern || !pszText )
		return false;

	const char *pPat = pszPattern;
	const char *pTxt = pszText;
	const char *pStarPat = NULL;
	const char *pStarTxt = NULL;

	while ( *pTxt )
	{
		if ( *pPat == '*' )
		{
			pStarPat = pPat++;
			pStarTxt = pTxt;
		}
		else if ( *pPat && ( tolower( static_cast<unsigned char>( *pPat ) ) == tolower( static_cast<unsigned char>( *pTxt ) ) ) )
		{
			++pPat;
			++pTxt;
		}
		else if ( pStarPat )
		{
			pPat = pStarPat + 1;
			pTxt = ++pStarTxt;
		}
		else
		{
			return false;
		}
	}

	while ( *pPat == '*' )
		++pPat;

	return ( *pPat == '\0' );
}

//-----------------------------------------------------------------------------
// Purpose: Read a keyfield from an entity's datamap_t hierarchy (x64-safe)
//-----------------------------------------------------------------------------
bool ReadEntityKeyfieldAsString( CBaseEntity *pEntity, const char *pszKeyName, char *pszOut, intp nOutSize )
{
	if ( !pEntity || !pszKeyName || !pszKeyName[0] || !pszOut || nOutSize <= 0 )
		return false;

	pszOut[0] = '\0';

	// Fast-path common pseudo-keyvalues
	if ( !V_stricmp( pszKeyName, "classname" ) )
	{
		V_strncpy( pszOut, pEntity->GetClassname(), static_cast<int>( nOutSize ) );
		return true;
	}
	if ( !V_stricmp( pszKeyName, "targetname" ) )
	{
		V_strncpy( pszOut, STRING( pEntity->GetEntityName() ), static_cast<int>( nOutSize ) );
		return ( pEntity->GetEntityName() != NULL_STRING );
	}
	if ( !V_stricmp( pszKeyName, "model" ) )
	{
		V_strncpy( pszOut, STRING( pEntity->GetModelName() ), static_cast<int>( nOutSize ) );
		return ( pEntity->GetModelName() != NULL_STRING );
	}
	if ( !V_stricmp( pszKeyName, "health" ) )
	{
		V_snprintf( pszOut, static_cast<int>( nOutSize ), "%d", pEntity->GetHealth() );
		return true;
	}
	if ( !V_stricmp( pszKeyName, "spawnflags" ) )
	{
		V_snprintf( pszOut, static_cast<int>( nOutSize ), "%d", pEntity->GetSpawnFlags() );
		return true;
	}

	// Walk datamap_t for FTYPEDESC_KEY fields using x64-safe intp offsets
	for ( datamap_t *pMap = pEntity->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
	{
		for ( int i = 0; i < pMap->dataNumFields; ++i )
		{
			const typedescription_t &field = pMap->dataDesc[i];
			if ( !( field.flags & FTYPEDESC_KEY ) || !field.externalName )
				continue;

			if ( V_stricmp( field.externalName, pszKeyName ) != 0 )
				continue;

			const char *pFieldPtr = reinterpret_cast<const char *>( pEntity ) + static_cast<intp>( field.fieldOffset[TD_OFFSET_NORMAL] );
			switch ( field.fieldType )
			{
			case FIELD_STRING:
			case FIELD_MODELNAME:
			case FIELD_SOUNDNAME:
			{
				const string_t iszVal = *reinterpret_cast<const string_t *>( pFieldPtr );
				V_strncpy( pszOut, ( iszVal != NULL_STRING ) ? STRING( iszVal ) : "", static_cast<int>( nOutSize ) );
				return true;
			}
			case FIELD_INTEGER:
			case FIELD_TICK:
				V_snprintf( pszOut, static_cast<int>( nOutSize ), "%d", *reinterpret_cast<const int *>( pFieldPtr ) );
				return true;
			case FIELD_SHORT:
				V_snprintf( pszOut, static_cast<int>( nOutSize ), "%d", static_cast<int>( *reinterpret_cast<const short *>( pFieldPtr ) ) );
				return true;
			case FIELD_CHARACTER:
				V_snprintf( pszOut, static_cast<int>( nOutSize ), "%d", static_cast<int>( *reinterpret_cast<const char *>( pFieldPtr ) ) );
				return true;
			case FIELD_BOOLEAN:
				V_snprintf( pszOut, static_cast<int>( nOutSize ), "%d", ( *reinterpret_cast<const bool *>( pFieldPtr ) ) ? 1 : 0 );
				return true;
			case FIELD_FLOAT:
			case FIELD_TIME:
				V_snprintf( pszOut, static_cast<int>( nOutSize ), "%g", *reinterpret_cast<const float *>( pFieldPtr ) );
				return true;
			case FIELD_VECTOR:
			case FIELD_POSITION_VECTOR:
			{
				const Vector &v = *reinterpret_cast<const Vector *>( pFieldPtr );
				V_snprintf( pszOut, static_cast<int>( nOutSize ), "%g %g %g", v.x, v.y, v.z );
				return true;
			}
			case FIELD_EHANDLE:
			{
				const EHANDLE &hEnt = *reinterpret_cast<const EHANDLE *>( pFieldPtr );
				CBaseEntity *pTarget = hEnt.Get();
				V_strncpy( pszOut, pTarget ? STRING( pTarget->GetEntityName() ) : "", static_cast<int>( nOutSize ) );
				return ( pTarget != NULL );
			}
			default:
				return false;
			}
		}
	}

	return false;
}

} // anonymous namespace

//=============================================================================
// 1. filter_activator_keyvalue (and Mapbase alias filter_activator_keyfield)
//=============================================================================
class CFilterActivatorKeyValue : public CBaseFilter
{
	DECLARE_CLASS( CFilterActivatorKeyValue, CBaseFilter );
	DECLARE_DATADESC();

public:
	string_t m_iszKeyName;
	string_t m_iszValue;

	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseFiltersExtended() )
			return false;

		if ( !pEntity || m_iszKeyName == NULL_STRING )
			return false;

		char szActual[256];
		const bool bFound = ReadEntityKeyfieldAsString( pEntity, STRING( m_iszKeyName ), szActual, static_cast<intp>( sizeof( szActual ) ) );
		if ( !bFound )
			return false;

		if ( m_iszValue == NULL_STRING )
			return true;

		return WildcardMatch( STRING( m_iszValue ), szActual );
	}

	void InputSetKeyName( inputdata_t &inputdata )
	{
		inputdata.value.Convert( FIELD_STRING );
		m_iszKeyName = inputdata.value.StringID();
	}

	void InputSetValue( inputdata_t &inputdata )
	{
		inputdata.value.Convert( FIELD_STRING );
		m_iszValue = inputdata.value.StringID();
	}
};

LINK_ENTITY_TO_CLASS( filter_activator_keyvalue, CFilterActivatorKeyValue );
LINK_ENTITY_TO_CLASS( filter_activator_keyfield, CFilterActivatorKeyValue );

BEGIN_DATADESC( CFilterActivatorKeyValue )
	DEFINE_KEYFIELD( m_iszKeyName, FIELD_STRING, "keyname" ),
	DEFINE_KEYFIELD( m_iszValue,   FIELD_STRING, "value" ),

	DEFINE_INPUTFUNC( FIELD_STRING, "SetKeyName", InputSetKeyName ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetField",   InputSetKeyName ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetValue",   InputSetValue ),
END_DATADESC()

//=============================================================================
// 2. filter_activator_model (ported from Mapbase CFilterModel)
//=============================================================================
class CFilterActivatorModel : public CBaseFilter
{
	DECLARE_CLASS( CFilterActivatorModel, CBaseFilter );
	DECLARE_DATADESC();

public:
	CFilterActivatorModel()
		: m_iszFilterModel( NULL_STRING )
		, m_iszFilterSkin( NULL_STRING )
	{
	}

	string_t m_iszFilterModel;
	string_t m_iszFilterSkin;

	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseFiltersExtended() )
			return false;

		if ( !pEntity || m_iszFilterModel == NULL_STRING )
			return false;

		const char *pszEntModel = STRING( pEntity->GetModelName() );
		if ( !WildcardMatch( STRING( m_iszFilterModel ), pszEntModel ) )
			return false;

		const char *pszSkin = ( m_iszFilterSkin != NULL_STRING ) ? STRING( m_iszFilterSkin ) : "";
		if ( !pszSkin[0] || FStrEq( pszSkin, "-1" ) )
			return true;

		CBaseAnimating *pAnim = pEntity->GetBaseAnimating();
		if ( !pAnim )
			return false;

		char szEntSkin[32];
		V_snprintf( szEntSkin, sizeof( szEntSkin ), "%d", pAnim->m_nSkin.Get() );
		return WildcardMatch( pszSkin, szEntSkin );
	}

	virtual bool KeyValue( const char *szKeyName, const char *szValue ) OVERRIDE
	{
		if ( FStrEq( szKeyName, "filtername" ) || FStrEq( szKeyName, "model" ) )
		{
			m_iszFilterModel = AllocPooledString( szValue );
			return true;
		}
		return BaseClass::KeyValue( szKeyName, szValue );
	}

	void InputSetModel( inputdata_t &inputdata )
	{
		inputdata.value.Convert( FIELD_STRING );
		m_iszFilterModel = inputdata.value.StringID();
	}

	void InputSetSkin( inputdata_t &inputdata )
	{
		inputdata.value.Convert( FIELD_STRING );
		m_iszFilterSkin = inputdata.value.StringID();
	}
};

LINK_ENTITY_TO_CLASS( filter_activator_model, CFilterActivatorModel );

BEGIN_DATADESC( CFilterActivatorModel )
	DEFINE_KEYFIELD( m_iszFilterModel, FIELD_STRING, "filtermodel" ),
	DEFINE_KEYFIELD( m_iszFilterSkin,  FIELD_STRING, "skin" ),

	DEFINE_INPUTFUNC( FIELD_STRING, "SetModel", InputSetModel ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetField", InputSetModel ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetSkin",  InputSetSkin ),
END_DATADESC()

//=============================================================================
// 3. filter_activator_flag
//=============================================================================
enum EFlagFilterSource : int32
{
	FLAG_SRC_ENTITY     = 0, // GetFlags() (FL_*)
	FLAG_SRC_SPAWNFLAGS = 1, // GetSpawnFlags()
	FLAG_SRC_EFFECTS    = 2, // GetEffects() (EF_*)
	FLAG_SRC_EFLAGS     = 3, // GetEFlags() (EFL_*)
};

enum EFlagMatchMode : int32
{
	FLAG_MATCH_ANY   = 0, // (actual & mask) != 0
	FLAG_MATCH_ALL   = 1, // (actual & mask) == mask
	FLAG_MATCH_EXACT = 2, // actual == mask
};

class CFilterActivatorFlag : public CBaseFilter
{
	DECLARE_CLASS( CFilterActivatorFlag, CBaseFilter );
	DECLARE_DATADESC();

public:
	CFilterActivatorFlag()
		: m_nFlags( 0 )
		, m_nFlagType( FLAG_SRC_ENTITY )
		, m_nMatchMode( FLAG_MATCH_ANY )
	{
	}

	int32 m_nFlags;
	int32 m_nFlagType;
	int32 m_nMatchMode;

	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseFiltersExtended() )
			return false;

		if ( !pEntity )
			return false;

		int32 nActual = 0;
		switch ( m_nFlagType )
		{
		case FLAG_SRC_ENTITY:
			nActual = pEntity->GetFlags();
			break;
		case FLAG_SRC_SPAWNFLAGS:
			nActual = pEntity->GetSpawnFlags();
			break;
		case FLAG_SRC_EFFECTS:
			nActual = pEntity->GetEffects();
			break;
		case FLAG_SRC_EFLAGS:
			nActual = pEntity->GetEFlags();
			break;
		default:
			return false;
		}

		switch ( m_nMatchMode )
		{
		case FLAG_MATCH_ALL:
			return ( nActual & m_nFlags ) == m_nFlags;
		case FLAG_MATCH_EXACT:
			return nActual == m_nFlags;
		case FLAG_MATCH_ANY:
		default:
			return ( nActual & m_nFlags ) != 0;
		}
	}

	void InputSetFlags( inputdata_t &inputdata )
	{
		m_nFlags = inputdata.value.Int();
	}
};

LINK_ENTITY_TO_CLASS( filter_activator_flag, CFilterActivatorFlag );

BEGIN_DATADESC( CFilterActivatorFlag )
	DEFINE_KEYFIELD( m_nFlags,     FIELD_INTEGER, "flags" ),
	DEFINE_KEYFIELD( m_nFlagType,  FIELD_INTEGER, "flagtype" ),
	DEFINE_KEYFIELD( m_nMatchMode, FIELD_INTEGER, "FilterType" ),

	DEFINE_INPUTFUNC( FIELD_INTEGER, "SetFlags", InputSetFlags ),
END_DATADESC()
