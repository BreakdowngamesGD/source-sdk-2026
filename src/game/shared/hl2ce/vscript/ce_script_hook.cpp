//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Hammer-placeable `script_hook` entity bridging I/O events
//          (`OnTrigger`, `OnEntitySpawned`, `OnNPCDied`) into the 64-bit
//          Squirrel VScript VM.
//
//          Gated at runtime by ce_config.h: ce_script_hook_enabled (bool)
//
//=============================================================================//

#include "cbase.h"
#include "ce_vscript_safe.h"
#include "ce_config.h"

#ifdef GAME_DLL
#include "vscript_server.h"
#include "entitylist.h"
#include "entityoutput.h"
#include "filters.h"
#include "GameEventListener.h"
#include "ai_basenpc.h"
#include "tier1/strtools.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

#ifdef GAME_DLL

//=============================================================================
// CCEScriptHook (`script_hook`)
//=============================================================================
class CCEScriptHook : public CLogicalEntity, public IEntityListener, public CGameEventListener
{
	DECLARE_CLASS( CCEScriptHook, CLogicalEntity );
	DECLARE_DATADESC();

public:
	CCEScriptHook()
		: m_bDisabled( false )
		, m_bListenSpawn( false )
		, m_bListenNPCDeath( false )
		, m_bListenersRegistered( false )
		, m_iszHookName( NULL_STRING )
		, m_iszScriptFunc( NULL_STRING )
		, m_iszFilterName( NULL_STRING )
		, m_iszClassFilter( NULL_STRING )
	{
	}

	virtual ~CCEScriptHook()
	{
		UnregisterListeners();
	}

	virtual void Activate() OVERRIDE
	{
		BaseClass::Activate();

		if ( m_iszFilterName != NULL_STRING )
		{
			m_hFilter = dynamic_cast<CBaseFilter *>( gEntList.FindEntityByName( NULL, m_iszFilterName ) );
		}

		RegisterListeners();
	}

	virtual void UpdateOnRemove() OVERRIDE
	{
		UnregisterListeners();
		BaseClass::UpdateOnRemove();
	}

	// IEntityListener
	virtual void OnEntitySpawned( CBaseEntity *pEntity ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseScriptHook() || m_bDisabled || !m_bListenSpawn )
			return;

		if ( !pEntity || pEntity == this || !PassesHookFilter( pEntity ) )
			return;

		m_OnEntitySpawned.FireOutput( pEntity, this );
		DispatchToSquirrel( "OnEntitySpawned", pEntity, this, pEntity, NULL );
	}

	// CGameEventListener
	virtual void FireGameEvent( IGameEvent *event ) OVERRIDE
	{
		if ( !hl2ce::GetConfig().UseScriptHook() || m_bDisabled || !m_bListenNPCDeath || !event )
			return;

		const char *pszEventName = event->GetName();
		if ( !pszEventName )
			return;

		if ( FStrEq( pszEventName, "entity_killed" ) )
		{
			const int nEntIndex      = event->GetInt( "entindex_killed", -1 );
			const int nAttackerIndex = event->GetInt( "entindex_attacker", -1 );
			CBaseEntity *pVictim     = ( nEntIndex > 0 ) ? UTIL_EntityByIndex( nEntIndex ) : NULL;
			CBaseEntity *pAttacker   = ( nAttackerIndex > 0 ) ? UTIL_EntityByIndex( nAttackerIndex ) : NULL;

			if ( pVictim && pVictim->IsNPC() && PassesHookFilter( pVictim ) )
			{
				m_OnNPCDied.FireOutput( pVictim, pAttacker ? pAttacker : this );
				DispatchToSquirrel( "OnNPCDied", pAttacker, this, pVictim, pAttacker );
			}
		}
	}

private:
	void RegisterListeners()
	{
		if ( m_bListenersRegistered )
			return;

		if ( m_bListenSpawn )
		{
			gEntList.AddListenerEntity( this );
		}
		if ( m_bListenNPCDeath )
		{
			ListenForGameEvent( "entity_killed" );
		}
		m_bListenersRegistered = true;
	}

	void UnregisterListeners()
	{
		if ( !m_bListenersRegistered )
			return;

		gEntList.RemoveListenerEntity( this );
		StopListeningForAllEvents();
		m_bListenersRegistered = false;
	}

	bool PassesHookFilter( CBaseEntity *pEntity )
	{
		if ( !pEntity )
			return false;

		if ( m_iszClassFilter != NULL_STRING && !FClassnameIs( pEntity, STRING( m_iszClassFilter ) ) )
			return false;

		CBaseFilter *pFilter = m_hFilter.Get();
		if ( pFilter && !pFilter->PassesFilter( this, pEntity ) )
			return false;

		return true;
	}

	void DispatchToSquirrel(
		const char *pszEventTag,
		CBaseEntity *pActivator,
		CBaseEntity *pCaller,
		CBaseEntity *pSubject,
		CBaseEntity *pAttacker )
	{
		if ( !g_pScriptVM || !hl2ce::GetConfig().UseScriptHook() )
			return;

		ScriptVariant_t paramsTable;
		g_pScriptVM->CreateTable( paramsTable );
		HSCRIPT hParams = ( paramsTable.GetType() == FIELD_HSCRIPT ) ? static_cast<HSCRIPT>( paramsTable ) : NULL;
		if ( !hl2ce::vscript::IsValidHandle( hParams ) )
			return;
		g_pScriptVM->SetValue( hParams, "event", pszEventTag ? pszEventTag : "" );
		g_pScriptVM->SetValue( hParams, "hook_name", ( m_iszHookName != NULL_STRING ) ? STRING( m_iszHookName ) : "" );
		g_pScriptVM->SetValue( hParams, "hook_entity", hl2ce::vscript::SafeToHScript( this ) );
		g_pScriptVM->SetValue( hParams, "activator", hl2ce::vscript::SafeToHScript( pActivator ) );
		g_pScriptVM->SetValue( hParams, "caller", hl2ce::vscript::SafeToHScript( pCaller ) );
		g_pScriptVM->SetValue( hParams, "entity", hl2ce::vscript::SafeToHScript( pSubject ) );
		g_pScriptVM->SetValue( hParams, "attacker", hl2ce::vscript::SafeToHScript( pAttacker ) );

		bool bExecuted = false;

		// 1. Fire named VScript hook if HookName is set
		if ( m_iszHookName != NULL_STRING )
		{
			RunScriptHook( STRING( m_iszHookName ), hParams );
			bExecuted = true;
		}

		// 2. Call optional Squirrel callback function directly (in entity scope or root scope)
		if ( m_iszScriptFunc != NULL_STRING )
		{
			HSCRIPT hScope = m_ScriptScope.IsInitialized() ? static_cast<HSCRIPT>( m_ScriptScope ) : NULL;
			HSCRIPT hFunc  = g_pScriptVM->LookupFunction( STRING( m_iszScriptFunc ), hScope );
			if ( !hl2ce::vscript::IsValidHandle( hFunc ) && hScope != NULL )
			{
				hFunc = g_pScriptVM->LookupFunction( STRING( m_iszScriptFunc ), NULL );
			}

			if ( hl2ce::vscript::IsValidHandle( hFunc ) )
			{
				ScriptVariant_t args[1];
				args[0] = paramsTable;
				g_pScriptVM->ExecuteFunction( hFunc, args, 1, NULL, hScope, true );
				g_pScriptVM->ReleaseFunction( hFunc );
				bExecuted = true;
			}
		}

		g_pScriptVM->ReleaseValue( paramsTable );

		if ( bExecuted )
		{
			m_OnHookExecuted.FireOutput( pActivator, this );
		}
	}

	// Inputs
	void InputTrigger( inputdata_t &inputdata )
	{
		if ( !hl2ce::GetConfig().UseScriptHook() || m_bDisabled )
			return;

		m_OnTrigger.FireOutput( inputdata.pActivator, this );
		DispatchToSquirrel( "OnTrigger", inputdata.pActivator, inputdata.pCaller, inputdata.pActivator, NULL );
	}

	void InputEnable( inputdata_t &inputdata )
	{
		m_bDisabled = false;
		RegisterListeners();
	}

	void InputDisable( inputdata_t &inputdata )
	{
		m_bDisabled = true;
	}

	void InputSetHookName( inputdata_t &inputdata )
	{
		inputdata.value.Convert( FIELD_STRING );
		m_iszHookName = inputdata.value.StringID();
	}

	void InputSetScriptFunction( inputdata_t &inputdata )
	{
		inputdata.value.Convert( FIELD_STRING );
		m_iszScriptFunc = inputdata.value.StringID();
	}

	bool                        m_bDisabled;
	bool                        m_bListenSpawn;
	bool                        m_bListenNPCDeath;
	bool                        m_bListenersRegistered;
	string_t                    m_iszHookName;
	string_t                    m_iszScriptFunc;
	string_t                    m_iszFilterName;
	string_t                    m_iszClassFilter;
	CHandle<CBaseFilter>        m_hFilter;

	COutputEvent                m_OnTrigger;
	COutputEvent                m_OnEntitySpawned;
	COutputEvent                m_OnNPCDied;
	COutputEvent                m_OnHookExecuted;
};

LINK_ENTITY_TO_CLASS( script_hook, CCEScriptHook );

BEGIN_DATADESC( CCEScriptHook )
	DEFINE_KEYFIELD( m_bDisabled,       FIELD_BOOLEAN, "StartDisabled" ),
	DEFINE_KEYFIELD( m_bListenSpawn,    FIELD_BOOLEAN, "ListenSpawn" ),
	DEFINE_KEYFIELD( m_bListenNPCDeath, FIELD_BOOLEAN, "ListenNPCDeath" ),
	DEFINE_KEYFIELD( m_iszHookName,     FIELD_STRING,  "HookName" ),
	DEFINE_KEYFIELD( m_iszScriptFunc,   FIELD_STRING,  "ScriptFunction" ),
	DEFINE_KEYFIELD( m_iszFilterName,   FIELD_STRING,  "EntityFilter" ),
	DEFINE_KEYFIELD( m_iszClassFilter,  FIELD_STRING,  "ClassFilter" ),
	DEFINE_FIELD(    m_hFilter,         FIELD_EHANDLE ),

	DEFINE_INPUTFUNC( FIELD_VOID,   "Trigger",           InputTrigger ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "Enable",            InputEnable ),
	DEFINE_INPUTFUNC( FIELD_VOID,   "Disable",           InputDisable ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetHookName",       InputSetHookName ),
	DEFINE_INPUTFUNC( FIELD_STRING, "SetScriptFunction", InputSetScriptFunction ),

	DEFINE_OUTPUT( m_OnTrigger,       "OnTrigger" ),
	DEFINE_OUTPUT( m_OnEntitySpawned, "OnEntitySpawned" ),
	DEFINE_OUTPUT( m_OnNPCDied,       "OnNPCDied" ),
	DEFINE_OUTPUT( m_OnHookExecuted,  "OnHookExecuted" ),
END_DATADESC()

#endif // GAME_DLL
