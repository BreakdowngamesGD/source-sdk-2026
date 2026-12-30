//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Runtime configuration loader (gamefig.cfg via KeyValues) supporting
//          bool and 0/1/2 mode flags, plus x64-safe .sav ABI header validation.
//
//=============================================================================//

#ifndef HL2CE_CE_CONFIG_H
#define HL2CE_CE_CONFIG_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"
#include "ce_backend.h"

//-----------------------------------------------------------------------------
// Extended .sav ABI compile-time guard:
//   0 = Stock Valve .sav datamap layout (default; preserves stock save compat)
//   1 = Extended HL2:CE fields serialized in CAI_BaseNPC / CNPC_PlayerCompanion
//-----------------------------------------------------------------------------
#ifndef HL2CE_SAVE_ABI_EXTENDED
#define HL2CE_SAVE_ABI_EXTENDED 0
#endif

class KeyValues;

#if defined( GAME_DLL ) && defined( USES_SAVERESTORE )
class ISaveRestoreBlockHandler;
ISaveRestoreBlockHandler *GetHL2CESaveRestoreBlockHandler();
#endif

namespace hl2ce
{

//-----------------------------------------------------------------------------
// Constants
//-----------------------------------------------------------------------------
static const char *const GAMEFIG_FILENAME = "gamefig.cfg";

// Fixed-width .sav ABI header constants (strictly 32-bit fields for x64 safety)
static const uint32 SAVE_ABI_MAGIC   = 0x45434C48u; // 'HLCE'
static const uint32 SAVE_ABI_VERSION = 1u;

//-----------------------------------------------------------------------------
// Tri-state / 0-1-2 feature mode values used in gamefig.cfg
//-----------------------------------------------------------------------------
enum EFeatureMode : int32
{
	MODE_OFF      = 0, // Stock / disabled
	MODE_STANDARD = 1, // HL2:CE standard enhancement / compatibility mode
	MODE_EXTENDED = 2, // HL2:CE extended / verbose / full mode
};

//-----------------------------------------------------------------------------
// Fixed-layout .sav ABI header (no pointers, no size_t/long, deterministic x64)
//-----------------------------------------------------------------------------
struct SaveABIHeader_t
{
	uint32 m_nMagic;        // Must equal SAVE_ABI_MAGIC
	uint32 m_nABIVersion;   // Must equal SAVE_ABI_VERSION
	uint32 m_nPointerSize;  // sizeof(void*) at save time (8 on x64, 4 on x86)
	uint32 m_nBackendMode;  // hl2ce::EBackendMode (0=sdk_workaround, 1=engine_native)
	uint32 m_nFeatureFlags; // Bitmask of save-affecting HL2:CE features
	uint32 m_nConfigHash;   // CRC32 of active save-affecting config state
};

COMPILE_TIME_ASSERT( sizeof( SaveABIHeader_t ) == ( 6 * sizeof( uint32 ) ) );

//-----------------------------------------------------------------------------
// Save-affecting feature bitmask flags stored in SaveABIHeader_t::m_nFeatureFlags
//-----------------------------------------------------------------------------
enum ESaveFeatureFlags : uint32
{
	SAVE_FLAG_NONE              = 0u,
	SAVE_FLAG_EPISODIC_BUILD    = ( 1u << 0 ),
	SAVE_FLAG_EPISODIC_FEATURES = ( 1u << 1 ),
	SAVE_FLAG_MAPBASE_COMPAT    = ( 1u << 2 ),
	SAVE_FLAG_AI_IMPROVEMENTS   = ( 1u << 3 ),
	SAVE_FLAG_ENTITY_IO_EXT     = ( 1u << 4 ),
	SAVE_FLAG_PHYS_ADAPTER      = ( 1u << 5 ),
	SAVE_FLAG_ABI_EXTENDED      = ( 1u << 6 ),
};

//-----------------------------------------------------------------------------
// Result of .sav ABI header validation
//-----------------------------------------------------------------------------
enum ESaveABIValidationResult : int32
{
	SAVE_ABI_OK = 0,
	SAVE_ABI_BAD_MAGIC,
	SAVE_ABI_VERSION_MISMATCH,
	SAVE_ABI_ARCH_MISMATCH,
	SAVE_ABI_BACKEND_MISMATCH,
	SAVE_ABI_CONFIG_DRIFT,
};

//-----------------------------------------------------------------------------
// HL2:CE Runtime Configuration
//-----------------------------------------------------------------------------
class CConfig
{
public:
	CConfig();
	~CConfig();

	// Resets all settings to safe defaults and releases cached KeyValues.
	void ResetToDefaults();

	// Loads gamefig.cfg from the mod search path (GAME).
	// Returns true if gamefig.cfg was found and parsed; false falls back to defaults.
	bool Load( const char *pszFilename = GAMEFIG_FILENAME );

	// Releases cached KeyValues on shutdown.
	void Shutdown();

	// Logs current config state to console.
	void DumpToConsole() const;

	// Status
	bool IsLoaded() const { return m_bLoaded; }
	const char *GetConfigProfile() const { return m_szProfile; }

	// Master & diagnostics toggles
	bool IsEnabled() const { return m_bEnabled; }
	int32 GetDiagnosticsMode() const { return m_nDiagnosticsMode; } // 0=off, 1=warnings, 2=verbose
	bool ValidateEntityIO() const { return m_bValidateEntityIO; }
	bool ValidateFilters() const { return m_bValidateFilters; }
	bool IsStrictSaveABI() const { return m_bStrictSaveABI; }

	// Compatibility / backend mode flags (0/1/2)
	int32 GetPhysRestoreMode() const { return m_nPhysRestoreMode; }
	int32 GetLocalTransferMode() const { return m_nLocalTransferMode; }

	// Roadmap feature gates (bool and 0/1/2 modes)
	int32 GetAIImprovementsMode() const { return m_nAIImprovementsMode; }
	int32 GetEntityIOMode() const { return m_nEntityIOMode; }
	int32 GetWeaponPolishMode() const { return m_nWeaponPolishMode; }
	int32 GetPlayerMovementMode() const { return m_nPlayerMovementMode; }
	int32 GetVisualFXMode() const { return m_nVisualFXMode; }

	bool UseEpisodicFeatures() const { return m_bEpisodicFeatures; }
	bool UseMapbaseCompat() const { return m_bMapbaseCompat; }
	bool PreserveVanillaGameplay() const { return m_bPreserveVanillaGameplay; }

	// Mapbase Entity / Logic / Filter Suite toggles
	bool UseLogicSuiteExtended() const { return m_bEnabled && m_bLogicSuiteExtended; }
	bool UseFiltersExtended() const { return m_bEnabled && m_bFiltersExtended; }
	bool UseEnvEntityMakerPlus() const { return m_bEnabled && m_bEnvEntityMakerPlus; }
	bool UseRadarWaypoints() const { return m_bEnabled && m_bRadarWaypoints; }

	// Mapbase Weapon, Attachment, Suit, and Movement toggles
	bool FixMuzzleDlightOrigin() const { return m_bEnabled && m_bFixMuzzleDlightOrigin; }
	bool FixReloadInterrupts() const { return m_bEnabled && m_bFixReloadInterrupts; }
	int32 GetWeaponParityMode() const { return m_bEnabled ? m_nWeaponParityMode : MODE_OFF; } // 0 = Stock, 1 = Mapbase
	int32 GetSuitAuxMode() const { return m_bEnabled ? m_nSuitAuxMode : MODE_OFF; }           // 0 = Unified AUX, 1 = EP2 separated flashlight
	bool UseMovementPolish() const { return m_bEnabled && m_bMovementPolish; }

	// Mapbase VScript & script_hook toggles
	bool UseVScriptSafeWrappers() const { return m_bEnabled && m_bVScriptSafeWrappers; }
	bool UseScriptHook() const { return m_bEnabled && m_bScriptHookEnabled; }

	// Mapbase AI, Rebel Squad, & Custom NPC Loadout toggles
	int32 GetAICombineTacticsMode() const { return m_bEnabled ? m_nAICombineTacticsMode : MODE_OFF; } // 0 = Stock, 1 = Mapbase
	int32 GetAIRebelCommandsMode() const { return m_bEnabled ? m_nAIRebelCommandsMode : MODE_OFF; }   // 0 = Stock, 1 = Mapbase
	bool UseNPCCustomLoadouts() const { return m_bEnabled && m_bNPCCustomLoadouts; }

	// Mapbase Remaining Standalone Entities & Extras toggle
	bool UseMapbaseExtras() const { return m_bEnabled && m_bMapbaseExtrasEnabled; }

	// Generic KeyValues lookup helpers for downstream HL2:CE modules
	bool GetBool( const char *pszSection, const char *pszKey, bool bDefault ) const;
	int32 GetMode( const char *pszSection, const char *pszKey, int32 nDefault, int32 nMin = MODE_OFF, int32 nMax = MODE_EXTENDED ) const;
	int32 GetInt( const char *pszSection, const char *pszKey, int32 nDefault ) const;
	float GetFloat( const char *pszSection, const char *pszKey, float flDefault ) const;
	const char *GetString( const char *pszSection, const char *pszKey, const char *pszDefault ) const;

	// Builds the current runtime .sav ABI header
	SaveABIHeader_t BuildCurrentSaveABIHeader() const;

	// Validates a restored .sav ABI header against the current runtime
	ESaveABIValidationResult ValidateSaveABIHeader(
		const SaveABIHeader_t &header,
		char *pszReasonOut = NULL,
		intp nReasonOutSize = 0 ) const;

private:
	static int32 ClampMode( int32 nValue, int32 nMin, int32 nMax );
	uint32 ComputeSaveConfigHash() const;
	uint32 ComputeSaveFeatureFlags() const;
	void ApplyParsedKeyValues( KeyValues *pRoot );

	KeyValues *m_pRootKV;
	bool m_bLoaded;
	char m_szProfile[64];

	// Core / diagnostics
	bool m_bEnabled;
	int32 m_nDiagnosticsMode;
	bool m_bValidateEntityIO;
	bool m_bValidateFilters;
	bool m_bStrictSaveABI;

	// Compatibility / backend
	int32 m_nPhysRestoreMode;
	int32 m_nLocalTransferMode;

	// Feature gates
	int32 m_nAIImprovementsMode;
	int32 m_nEntityIOMode;
	int32 m_nWeaponPolishMode;
	int32 m_nPlayerMovementMode;
	int32 m_nVisualFXMode;

	bool m_bEpisodicFeatures;
	bool m_bMapbaseCompat;
	bool m_bPreserveVanillaGameplay;

	bool m_bLogicSuiteExtended;
	bool m_bFiltersExtended;
	bool m_bEnvEntityMakerPlus;
	bool m_bRadarWaypoints;

	bool  m_bFixMuzzleDlightOrigin;
	bool  m_bFixReloadInterrupts;
	int32 m_nWeaponParityMode;
	int32 m_nSuitAuxMode;
	bool  m_bMovementPolish;

	bool  m_bVScriptSafeWrappers;
	bool  m_bScriptHookEnabled;

	int32 m_nAICombineTacticsMode;
	int32 m_nAIRebelCommandsMode;
	bool  m_bNPCCustomLoadouts;

	bool  m_bMapbaseExtrasEnabled;
};

// Global config accessor
CConfig &GetConfig();

} // namespace hl2ce

#endif // HL2CE_CE_CONFIG_H
