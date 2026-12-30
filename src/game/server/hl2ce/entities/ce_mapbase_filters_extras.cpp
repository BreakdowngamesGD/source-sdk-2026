//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Remaining standalone Mapbase Filter entities (x64-safe).
//          Gated at runtime by ce_config.h: ce_mapbase_extras_enabled (bool).
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"
#include "filters.h"
#include "entitylist.h"
#include "ai_basenpc.h"
#include "ai_squad.h"
#include "ai_criteria.h"
#include "basecombatweapon.h"
#include "decals.h"
#include "vphysics_interface.h"
#include "vscript_server.h"
#include "vscript/ce_vscript_safe.h"
#include "tier1/strtools.h"

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//=============================================================================
// 1. filter_activator_classify
//=============================================================================
class CFilterClassify : public CBaseFilter
{
	DECLARE_CLASS( CFilterClassify, CBaseFilter );
	DECLARE_DATADESC();
public:
	int32 m_nClassify;
	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity )
			return false;
		return ( static_cast<int32>( pEntity->Classify() ) == m_nClassify );
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_classify, CFilterClassify );
BEGIN_DATADESC( CFilterClassify )
	DEFINE_KEYFIELD( m_nClassify, FIELD_INTEGER, "filterclass" ),
END_DATADESC()

//=============================================================================
// 2. filter_activator_context
//=============================================================================
class CFilterContext : public CBaseFilter
{
	DECLARE_CLASS( CFilterContext, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszContextName;
	string_t m_iszContextValue;
	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity || m_iszContextName == NULL_STRING )
			return false;
		const char *pszName = STRING( m_iszContextName );
		AI_CriteriaSet set;
		pEntity->ModifyOrAppendCriteria( set );
		const int idx = set.FindCriterionIndex( pszName );
		if ( idx < 0 )
			return false;
		if ( m_iszContextValue == NULL_STRING )
			return true;
		const char *pszVal = set.GetValue( idx );
		return ( pszVal && !V_stricmp( pszVal, STRING( m_iszContextValue ) ) );
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_context, CFilterContext );
BEGIN_DATADESC( CFilterContext )
	DEFINE_KEYFIELD( m_iszContextName,  FIELD_STRING, "ResponseContext" ),
	DEFINE_KEYFIELD( m_iszContextValue, FIELD_STRING, "ContextValue" ),
END_DATADESC()

//=============================================================================
// 3. filter_activator_squad
//=============================================================================
class CFilterSquad : public CBaseFilter
{
	DECLARE_CLASS( CFilterSquad, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszSquadName;
	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity || m_iszSquadName == NULL_STRING )
			return false;
		CAI_BaseNPC *pNPC = pEntity->MyNPCPointer();
		if ( !pNPC || !pNPC->GetSquad() )
			return false;
		return !V_stricmp( pNPC->GetSquad()->GetName(), STRING( m_iszSquadName ) );
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_squad, CFilterSquad );
BEGIN_DATADESC( CFilterSquad )
	DEFINE_KEYFIELD( m_iszSquadName, FIELD_STRING, "filtersquad" ),
END_DATADESC()

//=============================================================================
// 4. filter_activator_hintgroup
//=============================================================================
class CFilterHintGroup : public CBaseFilter
{
	DECLARE_CLASS( CFilterHintGroup, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszHintGroup;
	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity || m_iszHintGroup == NULL_STRING )
			return false;
		CAI_BaseNPC *pNPC = pEntity->MyNPCPointer();
		if ( !pNPC )
			return false;
		return ( pNPC->GetHintGroup() == m_iszHintGroup );
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_hintgroup, CFilterHintGroup );
BEGIN_DATADESC( CFilterHintGroup )
	DEFINE_KEYFIELD( m_iszHintGroup, FIELD_STRING, "filterhintgroup" ),
END_DATADESC()

//=============================================================================
// 5. filter_activator_relationship
//=============================================================================
class CFilterRelationship : public CBaseFilter
{
	DECLARE_CLASS( CFilterRelationship, CBaseFilter );
	DECLARE_DATADESC();
public:
	CFilterRelationship() : m_nDisposition( D_HT ), m_bReciprocal( false ) {}
	int32   m_nDisposition;
	bool    m_bReciprocal;
	EHANDLE m_hSubject;

	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity )
			return false;
		CBaseEntity *pSub = NULL;
		if ( m_target != NULL_STRING )
		{
			if ( !m_hSubject )
				m_hSubject = gEntList.FindEntityByName( NULL, m_target, this, pEntity, pCaller );
			pSub = m_hSubject.Get();
		}
		if ( !pSub )
			pSub = pCaller;
		if ( !pSub )
			return false;
		CBaseCombatCharacter *pBCC = pSub->MyCombatCharacterPointer();
		if ( !pBCC )
			return false;
		bool bPass = ( static_cast<int32>( pBCC->IRelationType( pEntity ) ) == m_nDisposition );
		if ( bPass && m_bReciprocal )
		{
			CBaseCombatCharacter *pOtherBCC = pEntity->MyCombatCharacterPointer();
			bPass = ( pOtherBCC && static_cast<int32>( pOtherBCC->IRelationType( pSub ) ) == m_nDisposition );
		}
		return bPass;
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_relationship, CFilterRelationship );
BEGIN_DATADESC( CFilterRelationship )
	DEFINE_KEYFIELD( m_nDisposition, FIELD_INTEGER, "disposition" ),
	DEFINE_KEYFIELD( m_bReciprocal,  FIELD_BOOLEAN, "reciprocal" ),
	DEFINE_FIELD( m_hSubject, FIELD_EHANDLE ),
END_DATADESC()

//=============================================================================
// 6. filter_activator_involume
//=============================================================================
class CFilterInVolume : public CBaseFilter
{
	DECLARE_CLASS( CFilterInVolume, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszVolumeName;
	EHANDLE  m_hVolume;

	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity || m_iszVolumeName == NULL_STRING )
			return false;
		if ( !m_hVolume )
			m_hVolume = gEntList.FindEntityByName( NULL, m_iszVolumeName );
		CBaseEntity *pVol = m_hVolume.Get();
		if ( !pVol )
			return false;
		Vector vMins, vMaxs;
		pVol->CollisionProp()->WorldSpaceAABB( &vMins, &vMaxs );
		const Vector &vPos = pEntity->WorldSpaceCenter();
		return ( vPos.x >= vMins.x && vPos.x <= vMaxs.x &&
				 vPos.y >= vMins.y && vPos.y <= vMaxs.y &&
				 vPos.z >= vMins.z && vPos.z <= vMaxs.z );
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_involume, CFilterInVolume );
BEGIN_DATADESC( CFilterInVolume )
	DEFINE_KEYFIELD( m_iszVolumeName, FIELD_STRING, "volume" ),
	DEFINE_FIELD( m_hVolume, FIELD_EHANDLE ),
END_DATADESC()

//=============================================================================
// 7. filter_activator_surfacedata
//=============================================================================
class CFilterSurfaceData : public CBaseFilter
{
	DECLARE_CLASS( CFilterSurfaceData, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszSurfaceProp;

	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity || m_iszSurfaceProp == NULL_STRING || !physprops )
			return false;
		trace_t tr;
		Vector vStart = pEntity->GetAbsOrigin() + Vector( 0, 0, 8 );
		Vector vEnd   = pEntity->GetAbsOrigin() - Vector( 0, 0, 32 );
		UTIL_TraceLine( vStart, vEnd, MASK_SOLID, pEntity, COLLISION_GROUP_NONE, &tr );
		if ( !tr.DidHit() )
			return false;
		const char *pszProp = physprops->GetPropName( tr.surface.surfaceProps );
		return ( pszProp && !V_stricmp( pszProp, STRING( m_iszSurfaceProp ) ) );
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_surfacedata, CFilterSurfaceData );
BEGIN_DATADESC( CFilterSurfaceData )
	DEFINE_KEYFIELD( m_iszSurfaceProp, FIELD_STRING, "surfaceprop" ),
END_DATADESC()

//=============================================================================
// 8. filter_activator_criteria
//=============================================================================
class CFilterCriteria : public CBaseFilter
{
	DECLARE_CLASS( CFilterCriteria, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszCriteriaKey;
	string_t m_iszCriteriaVal;
	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity || m_iszCriteriaKey == NULL_STRING )
			return false;
		AI_CriteriaSet set;
		pEntity->ModifyOrAppendCriteria( set );
		const int idx = set.FindCriterionIndex( STRING( m_iszCriteriaKey ) );
		if ( idx < 0 )
			return false;
		if ( m_iszCriteriaVal == NULL_STRING )
			return true;
		const char *pszVal = set.GetValue( idx );
		return ( pszVal && !V_stricmp( pszVal, STRING( m_iszCriteriaVal ) ) );
	}
};
LINK_ENTITY_TO_CLASS( filter_activator_criteria, CFilterCriteria );
BEGIN_DATADESC( CFilterCriteria )
	DEFINE_KEYFIELD( m_iszCriteriaKey, FIELD_STRING, "criteriakey" ),
	DEFINE_KEYFIELD( m_iszCriteriaVal, FIELD_STRING, "criteriavalue" ),
END_DATADESC()

//=============================================================================
// 9-11. filter_redirect_inflictor, filter_redirect_weapon, filter_redirect_owner
//=============================================================================
class CFilterRedirectBase : public CBaseFilter
{
	DECLARE_CLASS( CFilterRedirectBase, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t             m_iszTargetFilter;
	CHandle<CBaseFilter> m_hTargetFilter;

	CBaseFilter *ResolveTargetFilter()
	{
		if ( !m_hTargetFilter && m_iszTargetFilter != NULL_STRING )
			m_hTargetFilter = dynamic_cast<CBaseFilter *>( gEntList.FindEntityByName( NULL, m_iszTargetFilter ) );
		return m_hTargetFilter.Get();
	}
};
BEGIN_DATADESC( CFilterRedirectBase )
	DEFINE_KEYFIELD( m_iszTargetFilter, FIELD_STRING, "filtername" ),
	DEFINE_FIELD( m_hTargetFilter, FIELD_EHANDLE ),
END_DATADESC()

class CFilterRedirectInflictor : public CFilterRedirectBase
{
	DECLARE_CLASS( CFilterRedirectInflictor, CFilterRedirectBase );
public:
	virtual bool PassesDamageFilterImpl( const CTakeDamageInfo &info ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() )
			return false;
		CBaseFilter *pF = ResolveTargetFilter();
		return pF ? pF->PassesFilter( this, info.GetInflictor() ) : ( info.GetInflictor() != NULL );
	}
};
LINK_ENTITY_TO_CLASS( filter_redirect_inflictor, CFilterRedirectInflictor );

class CFilterRedirectWeapon : public CFilterRedirectBase
{
	DECLARE_CLASS( CFilterRedirectWeapon, CFilterRedirectBase );
public:
	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity )
			return false;
		CBaseCombatCharacter *pBCC = pEntity->MyCombatCharacterPointer();
		CBaseEntity *pWep = pBCC ? pBCC->GetActiveWeapon() : NULL;
		CBaseFilter *pF = ResolveTargetFilter();
		return pF ? pF->PassesFilter( pCaller, pWep ) : ( pWep != NULL );
	}
};
LINK_ENTITY_TO_CLASS( filter_redirect_weapon, CFilterRedirectWeapon );

class CFilterRedirectOwner : public CFilterRedirectBase
{
	DECLARE_CLASS( CFilterRedirectOwner, CFilterRedirectBase );
public:
	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !pEntity )
			return false;
		CBaseEntity *pOwner = pEntity->GetOwnerEntity();
		CBaseFilter *pF = ResolveTargetFilter();
		return pF ? pF->PassesFilter( pCaller, pOwner ) : ( pOwner != NULL );
	}
};
LINK_ENTITY_TO_CLASS( filter_redirect_owner, CFilterRedirectOwner );

//=============================================================================
// 12. filter_script (64-bit safe Squirrel VScript predicate filter)
//=============================================================================
class CFilterScript : public CBaseFilter
{
	DECLARE_CLASS( CFilterScript, CBaseFilter );
	DECLARE_DATADESC();
public:
	string_t m_iszFuncName;

	virtual bool PassesFilterImpl( CBaseEntity *pCaller, CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseMapbaseExtras() || !g_pScriptVM || m_iszFuncName == NULL_STRING )
			return false;

		HSCRIPT hScope = m_ScriptScope.IsInitialized() ? static_cast<HSCRIPT>( m_ScriptScope ) : NULL;
		HSCRIPT hFunc  = g_pScriptVM->LookupFunction( STRING( m_iszFuncName ), hScope );
		if ( !hl2ce::vscript::IsValidHandle( hFunc ) && hScope != NULL )
			hFunc = g_pScriptVM->LookupFunction( STRING( m_iszFuncName ), NULL );
		if ( !hl2ce::vscript::IsValidHandle( hFunc ) )
			return false;

		ScriptVariant_t args[2];
		args[0] = hl2ce::vscript::SafeToHScript( pCaller );
		args[1] = hl2ce::vscript::SafeToHScript( pEntity );
		ScriptVariant_t retVal;
		g_pScriptVM->ExecuteFunction( hFunc, args, 2, &retVal, hScope, true );
		g_pScriptVM->ReleaseFunction( hFunc );

		bool bPass = false;
		if ( retVal.GetType() == FIELD_BOOLEAN )
			bPass = static_cast<bool>( retVal );
		else if ( retVal.GetType() == FIELD_INTEGER )
			bPass = ( static_cast<int>( retVal ) != 0 );
		return bPass;
	}
};
LINK_ENTITY_TO_CLASS( filter_script, CFilterScript );
BEGIN_DATADESC( CFilterScript )
	DEFINE_KEYFIELD( m_iszFuncName, FIELD_STRING, "ScriptFunction" ),
END_DATADESC()
