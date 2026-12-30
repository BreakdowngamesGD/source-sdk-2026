//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Runtime configuration loader (gamefig.cfg via KeyValues) supporting
//          bool and 0/1/2 mode flags, plus x64-safe .sav ABI header validation.
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"

#include "filesystem.h"
#include "igamesystem.h"
#include "KeyValues.h"
#include "tier1/checksum_crc.h"
#include "tier1/strtools.h"
#include "convar.h"

#if defined( GAME_DLL ) && defined( USES_SAVERESTORE )
#include "isaverestore.h"
#endif

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

namespace hl2ce
{

//-----------------------------------------------------------------------------
// Global config instance
//-----------------------------------------------------------------------------
static CConfig s_Config;

CConfig &GetConfig()
{
	return s_Config;
}

//-----------------------------------------------------------------------------
// Constructor / Destructor
//-----------------------------------------------------------------------------
CConfig::CConfig()
	: m_pRootKV( NULL )
	, m_bLoaded( false )
{
	ResetToDefaults();
}

CConfig::~CConfig()
{
	Shutdown();
}

//-----------------------------------------------------------------------------
// Purpose: Reset all runtime toggles to safe defaults
//-----------------------------------------------------------------------------
void CConfig::ResetToDefaults()
{
	if ( m_pRootKV )
	{
		m_pRootKV->deleteThis();
		m_pRootKV = NULL;
	}

	m_bLoaded = false;

#ifdef HL2_EPISODIC
	V_strncpy( m_szProfile, "episodic_default", sizeof( m_szProfile ) );
	m_bEpisodicFeatures = true;
#else
	V_strncpy( m_szProfile, "hl2_default", sizeof( m_szProfile ) );
	m_bEpisodicFeatures = false;
#endif

	// Core / diagnostics
	m_bEnabled          = true;
	m_nDiagnosticsMode  = MODE_STANDARD; // 1 = warnings on map load
	m_bValidateEntityIO = true;
	m_bValidateFilters  = true;
	m_bStrictSaveABI    = false;

	// Compatibility / backend defaults
#if HL2CE_ENGINE_NATIVE
	m_nPhysRestoreMode   = MODE_EXTENDED; // 2 = engine native
	m_nLocalTransferMode = MODE_EXTENDED; // 2 = engine native
#else
	m_nPhysRestoreMode   = MODE_STANDARD; // 1 = 4Rock4 reference adapter
	m_nLocalTransferMode = MODE_STANDARD; // 1 = SDK workaround
#endif

	// Feature gates (safe conservative defaults for Phase 1 foundation)
	m_nAIImprovementsMode = MODE_OFF;
	m_nEntityIOMode       = MODE_OFF;
	m_nWeaponPolishMode   = MODE_OFF;
	m_nPlayerMovementMode = MODE_OFF;
	m_nVisualFXMode       = MODE_OFF;

	m_bMapbaseCompat          = false;
	m_bPreserveVanillaGameplay = true;

	// Mapbase Entity / Logic / Filter Suite toggles
	m_bLogicSuiteExtended = true;
	m_bFiltersExtended    = true;
	m_bEnvEntityMakerPlus = true;
	m_bRadarWaypoints     = true;

	// Mapbase Weapon, Attachment, Suit, and Movement toggles
	m_bFixMuzzleDlightOrigin = true;
	m_bFixReloadInterrupts   = true;
	m_nWeaponParityMode      = MODE_STANDARD; // 1 = Mapbase
#ifdef HL2_EPISODIC
	m_nSuitAuxMode           = MODE_STANDARD; // 1 = EP2 separated flashlight
#else
	m_nSuitAuxMode           = MODE_OFF;      // 0 = Stock unified AUX
#endif
	m_bMovementPolish        = true;

	// Mapbase VScript & script_hook toggles
	m_bVScriptSafeWrappers   = true;
	m_bScriptHookEnabled     = true;

	// Mapbase AI, Rebel Squad, & Custom NPC Loadout toggles
	m_nAICombineTacticsMode  = MODE_STANDARD; // 1 = Mapbase
	m_nAIRebelCommandsMode   = MODE_STANDARD; // 1 = Mapbase
	m_bNPCCustomLoadouts     = true;

	// Mapbase Remaining Standalone Entities & Extras
	m_bMapbaseExtrasEnabled  = true;
}

//-----------------------------------------------------------------------------
// Purpose: Clamp a 0/1/2 mode flag to its valid range
//-----------------------------------------------------------------------------
int32 CConfig::ClampMode( int32 nValue, int32 nMin, int32 nMax )
{
	if ( nValue < nMin )
		return nMin;
	if ( nValue > nMax )
		return nMax;
	return nValue;
}

//-----------------------------------------------------------------------------
// Purpose: Apply parsed KeyValues sections to strongly-typed fields
//-----------------------------------------------------------------------------
void CConfig::ApplyParsedKeyValues( KeyValues *pRoot )
{
	if ( !pRoot )
		return;

	const char *pszProfile = pRoot->GetString( "profile", m_szProfile );
	if ( pszProfile && pszProfile[0] )
	{
		V_strncpy( m_szProfile, pszProfile, sizeof( m_szProfile ) );
	}

	m_bEnabled = ( pRoot->GetInt( "enabled", m_bEnabled ? 1 : 0 ) != 0 );

	// Diagnostics section
	m_nDiagnosticsMode  = GetMode( "Diagnostics", "mode", m_nDiagnosticsMode );
	m_bValidateEntityIO = GetBool( "Diagnostics", "validate_entity_io", m_bValidateEntityIO );
	m_bValidateFilters  = GetBool( "Diagnostics", "validate_filters", m_bValidateFilters );
	m_bStrictSaveABI    = GetBool( "Diagnostics", "strict_save_abi", m_bStrictSaveABI );

	// Compatibility section
	m_nPhysRestoreMode   = GetMode( "Compatibility", "phys_restore_mode", m_nPhysRestoreMode );
	m_nLocalTransferMode = GetMode( "Compatibility", "local_transfer_mode", m_nLocalTransferMode );

	// Features section
	m_nAIImprovementsMode      = GetMode( "Features", "ai_improvements_mode", m_nAIImprovementsMode );
	m_nEntityIOMode            = GetMode( "Features", "entity_io_mode", m_nEntityIOMode );
	m_nWeaponPolishMode        = GetMode( "Features", "weapon_polish_mode", m_nWeaponPolishMode );
	m_nPlayerMovementMode      = GetMode( "Features", "player_movement_mode", m_nPlayerMovementMode );
	m_nVisualFXMode            = GetMode( "Features", "visual_fx_mode", m_nVisualFXMode );
	m_bEpisodicFeatures        = GetBool( "Features", "episodic_features", m_bEpisodicFeatures );
	m_bMapbaseCompat           = GetBool( "Features", "mapbase_compat", m_bMapbaseCompat );
	m_bPreserveVanillaGameplay = GetBool( "Features", "preserve_vanilla_gameplay", m_bPreserveVanillaGameplay );

	m_bLogicSuiteExtended = GetBool( "Features", "ce_logic_suite_extended", m_bLogicSuiteExtended );
	m_bFiltersExtended    = GetBool( "Features", "ce_filters_extended", m_bFiltersExtended );
	m_bEnvEntityMakerPlus = GetBool( "Features", "ce_env_entity_maker_plus", m_bEnvEntityMakerPlus );
	m_bRadarWaypoints     = GetBool( "Features", "ce_radar_waypoints", m_bRadarWaypoints );

	m_bFixMuzzleDlightOrigin = GetBool( "Features", "ce_fix_muzzle_dlight_origin", m_bFixMuzzleDlightOrigin );
	m_bFixReloadInterrupts   = GetBool( "Features", "ce_fix_reload_interrupts", m_bFixReloadInterrupts );
	m_nWeaponParityMode      = GetMode( "Features", "ce_weapon_parity_mode", m_nWeaponParityMode, MODE_OFF, MODE_STANDARD );
	m_nSuitAuxMode           = GetMode( "Features", "ce_suit_aux_mode", m_nSuitAuxMode, MODE_OFF, MODE_STANDARD );
	m_bMovementPolish        = GetBool( "Features", "ce_movement_polish", m_bMovementPolish );

	m_bVScriptSafeWrappers   = GetBool( "Features", "ce_vscript_safe_wrappers", m_bVScriptSafeWrappers );
	m_bScriptHookEnabled     = GetBool( "Features", "ce_script_hook_enabled", m_bScriptHookEnabled );

	m_nAICombineTacticsMode  = GetMode( "Features", "ce_ai_combine_tactics", m_nAICombineTacticsMode, MODE_OFF, MODE_STANDARD );
	m_nAIRebelCommandsMode   = GetMode( "Features", "ce_ai_rebel_commands", m_nAIRebelCommandsMode, MODE_OFF, MODE_STANDARD );
	m_bNPCCustomLoadouts     = GetBool( "Features", "ce_npc_custom_loadouts", m_bNPCCustomLoadouts );

	m_bMapbaseExtrasEnabled  = GetBool( "Features", "ce_mapbase_extras_enabled", m_bMapbaseExtrasEnabled );
}

//-----------------------------------------------------------------------------
// Purpose: Load gamefig.cfg from GAME search path
//-----------------------------------------------------------------------------
bool CConfig::Load( const char *pszFilename )
{
	ResetToDefaults();

	if ( !pszFilename || !pszFilename[0] )
	{
		pszFilename = GAMEFIG_FILENAME;
	}

	if ( !filesystem )
	{
		DevWarning( "[HL2:CE] Filesystem unavailable while loading '%s'; using defaults.\n", pszFilename );
		return false;
	}

	KeyValues *pKV = new KeyValues( "GameFig" );
	if ( !pKV->LoadFromFile( filesystem, pszFilename, "GAME" ) )
	{
		pKV->deleteThis();
		DevMsg( "[HL2:CE] '%s' not found in GAME path; using built-in defaults (profile=%s, backend=%s).\n",
			pszFilename, m_szProfile, GetBackend().GetName() );
		return false;
	}

	m_pRootKV = pKV;
	m_bLoaded = true;
	ApplyParsedKeyValues( m_pRootKV );

	DevMsg( "[HL2:CE] Loaded '%s' (profile=%s, backend=%s, diag=%d, strict_abi=%d).\n",
		pszFilename, m_szProfile, GetBackend().GetName(), m_nDiagnosticsMode, m_bStrictSaveABI ? 1 : 0 );

	return true;
}

//-----------------------------------------------------------------------------
// Purpose: Clean up owned KeyValues memory
//-----------------------------------------------------------------------------
void CConfig::Shutdown()
{
	if ( m_pRootKV )
	{
		m_pRootKV->deleteThis();
		m_pRootKV = NULL;
	}
	m_bLoaded = false;
}

//-----------------------------------------------------------------------------
// Purpose: Generic KeyValues accessors
//-----------------------------------------------------------------------------
bool CConfig::GetBool( const char *pszSection, const char *pszKey, bool bDefault ) const
{
	if ( !m_pRootKV || !pszKey || !pszKey[0] )
		return bDefault;

	KeyValues *pSub = ( pszSection && pszSection[0] ) ? m_pRootKV->FindKey( pszSection ) : m_pRootKV;
	if ( !pSub )
		return bDefault;

	return ( pSub->GetInt( pszKey, bDefault ? 1 : 0 ) != 0 );
}

int32 CConfig::GetMode( const char *pszSection, const char *pszKey, int32 nDefault, int32 nMin, int32 nMax ) const
{
	const int32 nRaw = GetInt( pszSection, pszKey, nDefault );
	return ClampMode( nRaw, nMin, nMax );
}

int32 CConfig::GetInt( const char *pszSection, const char *pszKey, int32 nDefault ) const
{
	if ( !m_pRootKV || !pszKey || !pszKey[0] )
		return nDefault;

	KeyValues *pSub = ( pszSection && pszSection[0] ) ? m_pRootKV->FindKey( pszSection ) : m_pRootKV;
	if ( !pSub )
		return nDefault;

	return static_cast<int32>( pSub->GetInt( pszKey, nDefault ) );
}

float CConfig::GetFloat( const char *pszSection, const char *pszKey, float flDefault ) const
{
	if ( !m_pRootKV || !pszKey || !pszKey[0] )
		return flDefault;

	KeyValues *pSub = ( pszSection && pszSection[0] ) ? m_pRootKV->FindKey( pszSection ) : m_pRootKV;
	if ( !pSub )
		return flDefault;

	return pSub->GetFloat( pszKey, flDefault );
}

const char *CConfig::GetString( const char *pszSection, const char *pszKey, const char *pszDefault ) const
{
	if ( !m_pRootKV || !pszKey || !pszKey[0] )
		return pszDefault;

	KeyValues *pSub = ( pszSection && pszSection[0] ) ? m_pRootKV->FindKey( pszSection ) : m_pRootKV;
	if ( !pSub )
		return pszDefault;

	return pSub->GetString( pszKey, pszDefault );
}

//-----------------------------------------------------------------------------
// Purpose: Compute save-affecting feature bitmask and CRC32 hash
//-----------------------------------------------------------------------------
uint32 CConfig::ComputeSaveFeatureFlags() const
{
	uint32 nFlags = SAVE_FLAG_NONE;

#ifdef HL2_EPISODIC
	nFlags |= SAVE_FLAG_EPISODIC_BUILD;
#endif
	if ( m_bEpisodicFeatures )
		nFlags |= SAVE_FLAG_EPISODIC_FEATURES;
	if ( m_bMapbaseCompat )
		nFlags |= SAVE_FLAG_MAPBASE_COMPAT;
	if ( m_nAIImprovementsMode > MODE_OFF )
		nFlags |= SAVE_FLAG_AI_IMPROVEMENTS;
	if ( m_nEntityIOMode > MODE_OFF )
		nFlags |= SAVE_FLAG_ENTITY_IO_EXT;
	if ( m_nPhysRestoreMode == MODE_STANDARD )
		nFlags |= SAVE_FLAG_PHYS_ADAPTER;
#if HL2CE_SAVE_ABI_EXTENDED
	nFlags |= SAVE_FLAG_ABI_EXTENDED;
#endif

	return nFlags;
}

uint32 CConfig::ComputeSaveConfigHash() const
{
	// Pack fixed-width 32-bit values so hash is identical across x64 compilers
	const uint32 rgValues[] =
	{
		static_cast<uint32>( GetBackend().GetMode() ),
		ComputeSaveFeatureFlags(),
		static_cast<uint32>( m_nPhysRestoreMode ),
		static_cast<uint32>( m_nAIImprovementsMode ),
		static_cast<uint32>( m_nEntityIOMode ),
		static_cast<uint32>( m_nWeaponPolishMode ),
		static_cast<uint32>( m_nPlayerMovementMode ),
	};

	CRC32_t crc;
	CRC32_Init( &crc );
	CRC32_ProcessBuffer( &crc, rgValues, static_cast<int>( sizeof( rgValues ) ) );
	CRC32_Final( &crc );
	return static_cast<uint32>( crc );
}

//-----------------------------------------------------------------------------
// Purpose: Build and validate .sav ABI header
//-----------------------------------------------------------------------------
SaveABIHeader_t CConfig::BuildCurrentSaveABIHeader() const
{
	SaveABIHeader_t header;
	header.m_nMagic        = SAVE_ABI_MAGIC;
	header.m_nABIVersion   = SAVE_ABI_VERSION;
	header.m_nPointerSize  = static_cast<uint32>( sizeof( void * ) );
	header.m_nBackendMode  = static_cast<uint32>( GetBackend().GetMode() );
	header.m_nFeatureFlags = ComputeSaveFeatureFlags();
	header.m_nConfigHash   = ComputeSaveConfigHash();
	return header;
}

ESaveABIValidationResult CConfig::ValidateSaveABIHeader(
	const SaveABIHeader_t &header,
	char *pszReasonOut,
	intp nReasonOutSize ) const
{
	const SaveABIHeader_t current = BuildCurrentSaveABIHeader();

	if ( header.m_nMagic != SAVE_ABI_MAGIC )
	{
		if ( pszReasonOut && nReasonOutSize > 0 )
		{
			V_snprintf( pszReasonOut, static_cast<int>( nReasonOutSize ),
				"Invalid HL2:CE save magic (got 0x%08X, expected 0x%08X)",
				header.m_nMagic, SAVE_ABI_MAGIC );
		}
		return SAVE_ABI_BAD_MAGIC;
	}

	if ( header.m_nABIVersion != current.m_nABIVersion )
	{
		if ( pszReasonOut && nReasonOutSize > 0 )
		{
			V_snprintf( pszReasonOut, static_cast<int>( nReasonOutSize ),
				"HL2:CE save ABI version mismatch (save=%u, runtime=%u)",
				header.m_nABIVersion, current.m_nABIVersion );
		}
		return SAVE_ABI_VERSION_MISMATCH;
	}

	if ( header.m_nPointerSize != current.m_nPointerSize )
	{
		if ( pszReasonOut && nReasonOutSize > 0 )
		{
			V_snprintf( pszReasonOut, static_cast<int>( nReasonOutSize ),
				"HL2:CE save pointer-size mismatch (save=%u-bit, runtime=%u-bit)",
				header.m_nPointerSize * 8u, current.m_nPointerSize * 8u );
		}
		return SAVE_ABI_ARCH_MISMATCH;
	}

	if ( header.m_nBackendMode != current.m_nBackendMode )
	{
		if ( pszReasonOut && nReasonOutSize > 0 )
		{
			V_snprintf( pszReasonOut, static_cast<int>( nReasonOutSize ),
				"HL2:CE save backend mismatch (save=%u, runtime=%u)",
				header.m_nBackendMode, current.m_nBackendMode );
		}
		return SAVE_ABI_BACKEND_MISMATCH;
	}

	if ( header.m_nFeatureFlags != current.m_nFeatureFlags || header.m_nConfigHash != current.m_nConfigHash )
	{
		if ( pszReasonOut && nReasonOutSize > 0 )
		{
			V_snprintf( pszReasonOut, static_cast<int>( nReasonOutSize ),
				"HL2:CE save feature/config drift (save flags=0x%08X hash=0x%08X, runtime flags=0x%08X hash=0x%08X)",
				header.m_nFeatureFlags, header.m_nConfigHash,
				current.m_nFeatureFlags, current.m_nConfigHash );
		}
		return SAVE_ABI_CONFIG_DRIFT;
	}

	if ( pszReasonOut && nReasonOutSize > 0 )
	{
		V_snprintf( pszReasonOut, static_cast<int>( nReasonOutSize ), "OK" );
	}
	return SAVE_ABI_OK;
}

//-----------------------------------------------------------------------------
// Purpose: Dump config summary to console
//-----------------------------------------------------------------------------
void CConfig::DumpToConsole() const
{
	const SaveABIHeader_t abi = BuildCurrentSaveABIHeader();
	Msg( "[HL2:CE] Config Dump (%s):\n", m_bLoaded ? GAMEFIG_FILENAME : "defaults" );
	Msg( "  profile                   = %s\n", m_szProfile );
	Msg( "  backend                   = %s (mode=%u, caps=0x%08X)\n",
		GetBackend().GetName(), static_cast<uint32>( GetBackend().GetMode() ), GetBackend().GetCapabilities() );
	Msg( "  enabled                   = %d\n", m_bEnabled ? 1 : 0 );
	Msg( "  diagnostics.mode          = %d (io=%d, filters=%d, strict_abi=%d)\n",
		m_nDiagnosticsMode, m_bValidateEntityIO ? 1 : 0, m_bValidateFilters ? 1 : 0, m_bStrictSaveABI ? 1 : 0 );
	Msg( "  compat.phys_restore_mode  = %d\n", m_nPhysRestoreMode );
	Msg( "  compat.local_transfer     = %d\n", m_nLocalTransferMode );
	Msg( "  features.ai_improvements  = %d\n", m_nAIImprovementsMode );
	Msg( "  features.entity_io_mode   = %d\n", m_nEntityIOMode );
	Msg( "  features.weapon_polish    = %d\n", m_nWeaponPolishMode );
	Msg( "  features.player_movement  = %d\n", m_nPlayerMovementMode );
	Msg( "  features.visual_fx_mode   = %d\n", m_nVisualFXMode );
	Msg( "  features.episodic         = %d\n", m_bEpisodicFeatures ? 1 : 0 );
	Msg( "  features.mapbase_compat   = %d\n", m_bMapbaseCompat ? 1 : 0 );
	Msg( "  features.preserve_vanilla = %d\n", m_bPreserveVanillaGameplay ? 1 : 0 );
	Msg( "  features.logic_suite_ext  = %d\n", m_bLogicSuiteExtended ? 1 : 0 );
	Msg( "  features.filters_extended = %d\n", m_bFiltersExtended ? 1 : 0 );
	Msg( "  features.ent_maker_plus   = %d\n", m_bEnvEntityMakerPlus ? 1 : 0 );
	Msg( "  features.radar_waypoints  = %d\n", m_bRadarWaypoints ? 1 : 0 );
	Msg( "  features.muzzle_dlight    = %d\n", m_bFixMuzzleDlightOrigin ? 1 : 0 );
	Msg( "  features.reload_interrupt = %d\n", m_bFixReloadInterrupts ? 1 : 0 );
	Msg( "  features.weapon_parity    = %d\n", m_nWeaponParityMode );
	Msg( "  features.suit_aux_mode    = %d\n", m_nSuitAuxMode );
	Msg( "  features.movement_polish  = %d\n", m_bMovementPolish ? 1 : 0 );
	Msg( "  features.vscript_wrappers = %d\n", m_bVScriptSafeWrappers ? 1 : 0 );
	Msg( "  features.script_hook      = %d\n", m_bScriptHookEnabled ? 1 : 0 );
	Msg( "  features.ai_combine       = %d\n", m_nAICombineTacticsMode );
	Msg( "  features.ai_rebel_cmds    = %d\n", m_nAIRebelCommandsMode );
	Msg( "  features.npc_loadouts     = %d\n", m_bNPCCustomLoadouts ? 1 : 0 );
	Msg( "  features.mapbase_extras   = %d\n", m_bMapbaseExtrasEnabled ? 1 : 0 );
	Msg( "  save_abi                  = v%u, %u-bit, flags=0x%08X, hash=0x%08X\n",
		abi.m_nABIVersion, abi.m_nPointerSize * 8u, abi.m_nFeatureFlags, abi.m_nConfigHash );
}

//-----------------------------------------------------------------------------
// AutoGameSystem: loads gamefig.cfg on DLL init and reloads on map load
//-----------------------------------------------------------------------------
class CHL2CEConfigGameSystem : public CAutoGameSystem
{
public:
	CHL2CEConfigGameSystem() : CAutoGameSystem( "HL2CE_ConfigSystem" ) {}

	virtual bool Init() OVERRIDE
	{
		GetConfig().Load( GAMEFIG_FILENAME );
		return true;
	}

	virtual void LevelInitPreEntity() OVERRIDE
	{
		GetConfig().Load( GAMEFIG_FILENAME );
	}

	virtual void Shutdown() OVERRIDE
	{
		GetConfig().Shutdown();
	}
};

static CHL2CEConfigGameSystem g_HL2CEConfigGameSystem;

//-----------------------------------------------------------------------------
// Developer ConCommands (server-scoped or client-scoped cleanly)
//-----------------------------------------------------------------------------
#ifdef CLIENT_DLL
CON_COMMAND( cl_hl2ce_reload_config, "Reload HL2:CE gamefig.cfg on the client." )
{
	GetConfig().Load( GAMEFIG_FILENAME );
	GetConfig().DumpToConsole();
}

CON_COMMAND( cl_hl2ce_dump_config, "Print active HL2:CE client configuration." )
{
	GetConfig().DumpToConsole();
}
#else
CON_COMMAND( hl2ce_reload_config, "Reload HL2:CE gamefig.cfg on the server." )
{
	GetConfig().Load( GAMEFIG_FILENAME );
	GetConfig().DumpToConsole();
}

CON_COMMAND( hl2ce_dump_config, "Print active HL2:CE server configuration." )
{
	GetConfig().DumpToConsole();
}
#endif

} // namespace hl2ce

//-----------------------------------------------------------------------------
// Server-side .sav ABI version header SaveRestoreBlockHandler
//-----------------------------------------------------------------------------
#if defined( GAME_DLL ) && defined( USES_SAVERESTORE )

static const short HL2CE_ABI_BLOCK_VERSION = 1;

class CHL2CE_SaveRestoreBlockHandler : public CDefSaveRestoreBlockHandler
{
public:
	CHL2CE_SaveRestoreBlockHandler()
		: m_bHeaderValid( false )
	{
		V_memset( &m_RestoredHeader, 0, sizeof( m_RestoredHeader ) );
	}

	virtual const char *GetBlockName() OVERRIDE
	{
		return "HL2CE_ABI";
	}

	virtual void WriteSaveHeaders( ISave *pSave ) OVERRIDE
	{
		short nVersion = HL2CE_ABI_BLOCK_VERSION;
		pSave->WriteShort( &nVersion );
	}

	virtual void Save( ISave *pSave ) OVERRIDE
	{
		const hl2ce::SaveABIHeader_t header = hl2ce::GetConfig().BuildCurrentSaveABIHeader();

		int nMagic        = static_cast<int>( header.m_nMagic );
		int nABIVersion   = static_cast<int>( header.m_nABIVersion );
		int nPointerSize  = static_cast<int>( header.m_nPointerSize );
		int nBackendMode  = static_cast<int>( header.m_nBackendMode );
		int nFeatureFlags = static_cast<int>( header.m_nFeatureFlags );
		int nConfigHash   = static_cast<int>( header.m_nConfigHash );

		pSave->StartBlock( "HL2CE_ABIHeader" );
		pSave->WriteInt( &nMagic );
		pSave->WriteInt( &nABIVersion );
		pSave->WriteInt( &nPointerSize );
		pSave->WriteInt( &nBackendMode );
		pSave->WriteInt( &nFeatureFlags );
		pSave->WriteInt( &nConfigHash );
		pSave->EndBlock();
	}

	virtual void ReadRestoreHeaders( IRestore *pRestore ) OVERRIDE
	{
		short nVersion = 0;
		pRestore->ReadShort( &nVersion );
		m_bHeaderValid = ( nVersion == HL2CE_ABI_BLOCK_VERSION );
		if ( !m_bHeaderValid )
		{
			Warning( "[HL2:CE] Unknown HL2CE_ABI save block version %d (expected %d).\n",
				static_cast<int>( nVersion ), static_cast<int>( HL2CE_ABI_BLOCK_VERSION ) );
		}
	}

	virtual void Restore( IRestore *pRestore, bool createPlayers ) OVERRIDE
	{
		if ( !m_bHeaderValid )
			return;

		pRestore->StartBlock();
		m_RestoredHeader.m_nMagic        = static_cast<uint32>( pRestore->ReadInt() );
		m_RestoredHeader.m_nABIVersion   = static_cast<uint32>( pRestore->ReadInt() );
		m_RestoredHeader.m_nPointerSize  = static_cast<uint32>( pRestore->ReadInt() );
		m_RestoredHeader.m_nBackendMode  = static_cast<uint32>( pRestore->ReadInt() );
		m_RestoredHeader.m_nFeatureFlags = static_cast<uint32>( pRestore->ReadInt() );
		m_RestoredHeader.m_nConfigHash   = static_cast<uint32>( pRestore->ReadInt() );
		pRestore->EndBlock();

		char szReason[256];
		const hl2ce::ESaveABIValidationResult eResult =
			hl2ce::GetConfig().ValidateSaveABIHeader( m_RestoredHeader, szReason, static_cast<intp>( sizeof( szReason ) ) );

		if ( eResult == hl2ce::SAVE_ABI_OK )
		{
			DevMsg( "[HL2:CE] Save ABI header verified (v%u, %u-bit, backend=%u).\n",
				m_RestoredHeader.m_nABIVersion,
				m_RestoredHeader.m_nPointerSize * 8u,
				m_RestoredHeader.m_nBackendMode );
		}
		else if ( eResult == hl2ce::SAVE_ABI_CONFIG_DRIFT && !hl2ce::GetConfig().IsStrictSaveABI() )
		{
			Warning( "[HL2:CE] Save ABI notice: %s\n", szReason );
		}
		else
		{
			Warning( "[HL2:CE] Save ABI validation failed: %s\n", szReason );
			if ( hl2ce::GetConfig().IsStrictSaveABI() )
			{
				Warning( "[HL2:CE] strict_save_abi=1 is active; save state may be incompatible with this build.\n" );
			}
		}
	}

private:
	bool m_bHeaderValid;
	hl2ce::SaveABIHeader_t m_RestoredHeader;
};

static CHL2CE_SaveRestoreBlockHandler g_HL2CESaveRestoreBlockHandler;

ISaveRestoreBlockHandler *GetHL2CESaveRestoreBlockHandler()
{
	return &g_HL2CESaveRestoreBlockHandler;
}

#endif // GAME_DLL && USES_SAVERESTORE
