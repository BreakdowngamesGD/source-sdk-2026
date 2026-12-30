//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Map-load entity I/O and filter verification hooks.
//
//=============================================================================//

#include "cbase.h"
#include "ce_diagnostics.h"
#include "ce_config.h"

#include "igamesystem.h"
#include "tier1/strtools.h"
#include "convar.h"

#ifndef CLIENT_DLL
#include "entitylist.h"
#include "entityoutput.h"
#include "filters.h"
#include "datamap.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace hl2ce
{

//-----------------------------------------------------------------------------
// Global diagnostics instance
//-----------------------------------------------------------------------------
static CDiagnostics s_Diagnostics;

CDiagnostics &GetDiagnostics()
{
	return s_Diagnostics;
}

CDiagnostics::CDiagnostics()
{
	m_LastSummary.Reset();
}

#ifndef CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: Check if an I/O target string is a built-in Source special target
//          or wildcard pattern that resolves dynamically at fire time.
//-----------------------------------------------------------------------------
static bool IsDynamicOrSpecialTarget( const char *pszTarget )
{
	if ( !pszTarget || !pszTarget[0] )
		return false;

	// Special Source entity targets (!activator, !caller, !self, !player, etc.)
	if ( pszTarget[0] == '!' )
		return true;

	// Wildcard targetnames (e.g. "combine_*")
	if ( V_strchr( pszTarget, '*' ) != NULL )
		return true;

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Check whether an entity's datamap hierarchy declares a given input
//-----------------------------------------------------------------------------
static bool EntityHasInput( CBaseEntity *pEntity, const char *pszInputName )
{
	if ( !pEntity || !pszInputName || !pszInputName[0] )
		return false;

	for ( datamap_t *pMap = pEntity->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
	{
		for ( int i = 0; i < pMap->dataNumFields; ++i )
		{
			const typedescription_t &field = pMap->dataDesc[i];
			if ( ( field.flags & FTYPEDESC_INPUT ) && field.externalName && !V_stricmp( field.externalName, pszInputName ) )
			{
				return true;
			}
		}
	}

	return false;
}

//-----------------------------------------------------------------------------
// Purpose: Format a human-readable identifier for an entity in diagnostic logs
//-----------------------------------------------------------------------------
static void FormatEntityLabel( CBaseEntity *pEntity, char *pszOut, intp nOutSize )
{
	if ( !pEntity )
	{
		V_snprintf( pszOut, static_cast<int>( nOutSize ), "<null>" );
		return;
	}

	const char *pszClass = pEntity->GetClassname();
	const char *pszName  = STRING( pEntity->GetEntityName() );
	if ( pszName && pszName[0] )
	{
		V_snprintf( pszOut, static_cast<int>( nOutSize ), "%s('%s'#%d)",
			pszClass ? pszClass : "unknown", pszName, pEntity->entindex() );
	}
	else
	{
		V_snprintf( pszOut, static_cast<int>( nOutSize ), "%s(#%d)",
			pszClass ? pszClass : "unknown", pEntity->entindex() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Walk all server entities and audit their CBaseEntityOutput chains
//-----------------------------------------------------------------------------
void CDiagnostics::AuditMapEntityIO( DiagnosticSummary_t &summary, bool bVerbose )
{
	for ( CBaseEntity *pEnt = gEntList.FirstEnt(); pEnt != NULL; pEnt = gEntList.NextEnt( pEnt ) )
	{
		++summary.m_nEntitiesScanned;

		char szSrcLabel[160];
		bool bHasLabel = false;

		for ( datamap_t *pMap = pEnt->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
		{
			for ( int i = 0; i < pMap->dataNumFields; ++i )
			{
				const typedescription_t &field = pMap->dataDesc[i];
				if ( !( field.flags & FTYPEDESC_OUTPUT ) || field.fieldType != FIELD_CUSTOM )
					continue;

				const intp nOffset = static_cast<intp>( field.fieldOffset[TD_OFFSET_NORMAL] );
				CBaseEntityOutput *pOutput = reinterpret_cast<CBaseEntityOutput *>(
					reinterpret_cast<char *>( pEnt ) + nOffset );

				if ( !pOutput )
					continue;

				++summary.m_nOutputsScanned;

				for ( CEventAction *pAction = pOutput->GetFirstAction(); pAction != NULL; pAction = pAction->m_pNext )
				{
					++summary.m_nActionsScanned;

					const char *pszTarget = STRING( pAction->m_iTarget );
					const char *pszInput  = STRING( pAction->m_iTargetInput );
					const char *pszOutName = field.externalName ? field.externalName : field.fieldName;

					if ( !pszTarget || !pszTarget[0] )
					{
						if ( !bHasLabel ) { FormatEntityLabel( pEnt, szSrcLabel, sizeof( szSrcLabel ) ); bHasLabel = true; }
						++summary.m_nIOWarnings;
						Warning( "[HL2:CE Diag/IO] %s.%s has an action with an empty target.\n", szSrcLabel, pszOutName );
						continue;
					}

					if ( !pszInput || !pszInput[0] )
					{
						if ( !bHasLabel ) { FormatEntityLabel( pEnt, szSrcLabel, sizeof( szSrcLabel ) ); bHasLabel = true; }
						++summary.m_nIOWarnings;
						Warning( "[HL2:CE Diag/IO] %s.%s -> '%s' has an empty target input.\n", szSrcLabel, pszOutName, pszTarget );
					}

					if ( pAction->m_flDelay < 0.0f )
					{
						if ( !bHasLabel ) { FormatEntityLabel( pEnt, szSrcLabel, sizeof( szSrcLabel ) ); bHasLabel = true; }
						++summary.m_nIOWarnings;
						Warning( "[HL2:CE Diag/IO] %s.%s -> '%s'.%s has negative delay (%.3f).\n",
							szSrcLabel, pszOutName, pszTarget, pszInput ? pszInput : "", pAction->m_flDelay );
					}

					if ( pAction->m_nTimesToFire == 0 )
					{
						if ( !bHasLabel ) { FormatEntityLabel( pEnt, szSrcLabel, sizeof( szSrcLabel ) ); bHasLabel = true; }
						++summary.m_nIOWarnings;
						if ( bVerbose )
						{
							Warning( "[HL2:CE Diag/IO] %s.%s -> '%s'.%s has m_nTimesToFire == 0.\n",
								szSrcLabel, pszOutName, pszTarget, pszInput ? pszInput : "" );
						}
					}

					// Target resolution check for static targetnames/classnames
					if ( !IsDynamicOrSpecialTarget( pszTarget ) )
					{
						CBaseEntity *pTargetEnt = gEntList.FindEntityByName( NULL, pszTarget );
						if ( !pTargetEnt )
						{
							pTargetEnt = gEntList.FindEntityByClassname( NULL, pszTarget );
						}

						if ( !pTargetEnt )
						{
							if ( bVerbose )
							{
								if ( !bHasLabel ) { FormatEntityLabel( pEnt, szSrcLabel, sizeof( szSrcLabel ) ); bHasLabel = true; }
								++summary.m_nIOWarnings;
								DevWarning( "[HL2:CE Diag/IO] %s.%s targets unresolved entity '%s' (may be template-spawned).\n",
									szSrcLabel, pszOutName, pszTarget );
							}
						}
						else if ( pszInput && pszInput[0] && !EntityHasInput( pTargetEnt, pszInput ) )
						{
							// Check if any matching named entity accepts the input before warning
							bool bAnyAccepts = false;
							for ( CBaseEntity *pIter = gEntList.FindEntityByName( pTargetEnt, pszTarget );
								  pIter != NULL;
								  pIter = gEntList.FindEntityByName( pIter, pszTarget ) )
							{
								if ( EntityHasInput( pIter, pszInput ) )
								{
									bAnyAccepts = true;
									break;
								}
							}

							if ( !bAnyAccepts )
							{
								if ( !bHasLabel ) { FormatEntityLabel( pEnt, szSrcLabel, sizeof( szSrcLabel ) ); bHasLabel = true; }
								++summary.m_nIOWarnings;
								Warning( "[HL2:CE Diag/IO] %s.%s -> '%s' (%s) does not declare input '%s'.\n",
									szSrcLabel, pszOutName, pszTarget, pTargetEnt->GetClassname(), pszInput );
							}
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: Audit CBaseFilter entities, filter_multi links, and damage filters
//-----------------------------------------------------------------------------
void CDiagnostics::AuditMapFilters( DiagnosticSummary_t &summary, bool bVerbose )
{
	for ( CBaseEntity *pEnt = gEntList.FirstEnt(); pEnt != NULL; pEnt = gEntList.NextEnt( pEnt ) )
	{
		// 1. Audit CBaseFilter instances
		CBaseFilter *pFilter = dynamic_cast<CBaseFilter *>( pEnt );
		if ( pFilter )
		{
			++summary.m_nFiltersScanned;

			char szFilterLabel[160];
			FormatEntityLabel( pFilter, szFilterLabel, sizeof( szFilterLabel ) );

			const char *pszFilterName = STRING( pFilter->GetEntityName() );
			if ( !pszFilterName || !pszFilterName[0] )
			{
				++summary.m_nFilterWarnings;
				if ( bVerbose )
				{
					Warning( "[HL2:CE Diag/Filter] %s has no targetname and cannot be referenced.\n", szFilterLabel );
				}
			}

			// Inspect filter_multi sub-filter references via datamap (no stock header edits needed)
			if ( FClassnameIs( pFilter, "filter_multi" ) )
			{
				for ( datamap_t *pMap = pFilter->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
				{
					for ( int i = 0; i < pMap->dataNumFields; ++i )
					{
						const typedescription_t &field = pMap->dataDesc[i];
						if ( field.fieldType != FIELD_STRING || !field.externalName )
							continue;

						if ( V_strnicmp( field.externalName, "Filter0", 7 ) != 0 )
							continue;

						const intp nOffset = static_cast<intp>( field.fieldOffset[TD_OFFSET_NORMAL] );
						const string_t iszSubFilter = *reinterpret_cast<const string_t *>(
							reinterpret_cast<const char *>( pFilter ) + nOffset );
						const char *pszSubName = STRING( iszSubFilter );
						if ( !pszSubName || !pszSubName[0] )
							continue;

						CBaseEntity *pSubEnt = gEntList.FindEntityByName( NULL, pszSubName );
						if ( !pSubEnt )
						{
							++summary.m_nFilterWarnings;
							Warning( "[HL2:CE Diag/Filter] %s.%s references missing filter '%s'.\n",
								szFilterLabel, field.externalName, pszSubName );
						}
						else if ( pSubEnt == pFilter )
						{
							++summary.m_nFilterWarnings;
							Warning( "[HL2:CE Diag/Filter] %s.%s references itself (recursive filter loop).\n",
								szFilterLabel, field.externalName );
						}
						else if ( dynamic_cast<CBaseFilter *>( pSubEnt ) == NULL )
						{
							++summary.m_nFilterWarnings;
							Warning( "[HL2:CE Diag/Filter] %s.%s references '%s' (%s), which is not a CBaseFilter.\n",
								szFilterLabel, field.externalName, pszSubName, pSubEnt->GetClassname() );
						}
					}
				}
			}
		}

		// 2. Audit damage filter references on any entity via datamap
		for ( datamap_t *pMap = pEnt->GetDataDescMap(); pMap != NULL; pMap = pMap->baseMap )
		{
			for ( int i = 0; i < pMap->dataNumFields; ++i )
			{
				const typedescription_t &field = pMap->dataDesc[i];
				if ( field.fieldType == FIELD_STRING && field.externalName && !V_stricmp( field.externalName, "damagefilter" ) )
				{
					const intp nOffset = static_cast<intp>( field.fieldOffset[TD_OFFSET_NORMAL] );
					const string_t iszDmgFilter = *reinterpret_cast<const string_t *>(
						reinterpret_cast<const char *>( pEnt ) + nOffset );
					const char *pszDmgFilter = STRING( iszDmgFilter );
					if ( pszDmgFilter && pszDmgFilter[0] )
					{
						CBaseEntity *pDmgFilterEnt = gEntList.FindEntityByName( NULL, pszDmgFilter );
						if ( !pDmgFilterEnt || dynamic_cast<CBaseFilter *>( pDmgFilterEnt ) == NULL )
						{
							char szEntLabel[160];
							FormatEntityLabel( pEnt, szEntLabel, sizeof( szEntLabel ) );
							++summary.m_nFilterWarnings;
							Warning( "[HL2:CE Diag/Filter] %s has unresolved/non-filter damagefilter '%s'.\n",
								szEntLabel, pszDmgFilter );
						}
					}
					break;
				}
			}
		}
	}
}

#endif // !CLIENT_DLL

//-----------------------------------------------------------------------------
// Purpose: Entry point for map-load verification
//-----------------------------------------------------------------------------
void CDiagnostics::RunMapAudit( const char *pszTriggerReason )
{
	const CConfig &cfg = GetConfig();
	if ( !cfg.IsEnabled() || cfg.GetDiagnosticsMode() <= MODE_OFF )
		return;

	const bool bVerbose = ( cfg.GetDiagnosticsMode() >= MODE_EXTENDED );

	m_LastSummary.Reset();
	const char *pszMapName = IGameSystem::MapName();
	if ( pszMapName && pszMapName[0] )
	{
		V_strncpy( m_LastSummary.m_szMapName, pszMapName, sizeof( m_LastSummary.m_szMapName ) );
	}
	else
	{
		V_strncpy( m_LastSummary.m_szMapName, "<unknown>", sizeof( m_LastSummary.m_szMapName ) );
	}

#ifdef CLIENT_DLL
	if ( bVerbose )
	{
		DevMsg( "[HL2:CE Diag/Client] %s map='%s' backend='%s' profile='%s'.\n",
			pszTriggerReason ? pszTriggerReason : "Audit",
			m_LastSummary.m_szMapName,
			GetBackend().GetName(),
			cfg.GetConfigProfile() );
	}
#else
	if ( cfg.ValidateEntityIO() )
	{
		AuditMapEntityIO( m_LastSummary, bVerbose );
	}

	if ( cfg.ValidateFilters() )
	{
		AuditMapFilters( m_LastSummary, bVerbose );
	}

	const int32 nTotalWarnings = m_LastSummary.m_nIOWarnings + m_LastSummary.m_nFilterWarnings;
	if ( bVerbose || nTotalWarnings > 0 )
	{
		Msg( "[HL2:CE Diag] %s map='%s' backend='%s': %d ents, %d outputs (%d actions, %d IO warn), %d filters (%d filter warn).\n",
			pszTriggerReason ? pszTriggerReason : "Audit",
			m_LastSummary.m_szMapName,
			GetBackend().GetName(),
			m_LastSummary.m_nEntitiesScanned,
			m_LastSummary.m_nOutputsScanned,
			m_LastSummary.m_nActionsScanned,
			m_LastSummary.m_nIOWarnings,
			m_LastSummary.m_nFiltersScanned,
			m_LastSummary.m_nFilterWarnings );
	}
	else
	{
		DevMsg( "[HL2:CE Diag] %s map='%s': clean (%d ents, %d outputs, %d filters).\n",
			pszTriggerReason ? pszTriggerReason : "Audit",
			m_LastSummary.m_szMapName,
			m_LastSummary.m_nEntitiesScanned,
			m_LastSummary.m_nOutputsScanned,
			m_LastSummary.m_nFiltersScanned );
	}
#endif
}

//-----------------------------------------------------------------------------
// AutoGameSystem: runs diagnostics on map load and save restore
//-----------------------------------------------------------------------------
class CHL2CEDiagnosticsGameSystem : public CAutoGameSystem
{
public:
	CHL2CEDiagnosticsGameSystem() : CAutoGameSystem( "HL2CE_DiagnosticsSystem" ) {}

	virtual void LevelInitPostEntity() OVERRIDE
	{
		GetDiagnostics().RunMapAudit( "LevelInitPostEntity" );
	}

	virtual void OnRestore() OVERRIDE
	{
		GetDiagnostics().RunMapAudit( "OnRestore" );
	}
};

static CHL2CEDiagnosticsGameSystem g_HL2CEDiagnosticsGameSystem;

#ifndef CLIENT_DLL
CON_COMMAND( hl2ce_audit_map, "Run HL2:CE entity I/O and filter diagnostics on the active map." )
{
	GetDiagnostics().RunMapAudit( "ManualAudit" );
}
#endif

} // namespace hl2ce
