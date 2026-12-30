//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Map-load entity I/O and filter verification hooks.
//
//=============================================================================//

#ifndef HL2CE_CE_DIAGNOSTICS_H
#define HL2CE_CE_DIAGNOSTICS_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"

namespace hl2ce
{

//-----------------------------------------------------------------------------
// Summary counters produced by a map-load diagnostics pass
//-----------------------------------------------------------------------------
struct DiagnosticSummary_t
{
	int32 m_nEntitiesScanned;
	int32 m_nOutputsScanned;
	int32 m_nActionsScanned;
	int32 m_nIOWarnings;
	int32 m_nFiltersScanned;
	int32 m_nFilterWarnings;
	char  m_szMapName[128];

	void Reset()
	{
		m_nEntitiesScanned = 0;
		m_nOutputsScanned  = 0;
		m_nActionsScanned  = 0;
		m_nIOWarnings      = 0;
		m_nFiltersScanned  = 0;
		m_nFilterWarnings  = 0;
		m_szMapName[0]     = '\0';
	}
};

//-----------------------------------------------------------------------------
// Diagnostics controller (invoked automatically on map load / restore, or via
// the hl2ce_audit_map console command on the server)
//-----------------------------------------------------------------------------
class CDiagnostics
{
public:
	CDiagnostics();

	// Runs configured map-load verification passes (Entity I/O + Filters).
	// On client builds, logs client-side readiness when verbose mode is active.
	void RunMapAudit( const char *pszTriggerReason = "LevelInitPostEntity" );

	// Returns the summary from the most recent audit pass.
	const DiagnosticSummary_t &GetLastSummary() const { return m_LastSummary; }

private:
#ifndef CLIENT_DLL
	void AuditMapEntityIO( DiagnosticSummary_t &summary, bool bVerbose );
	void AuditMapFilters( DiagnosticSummary_t &summary, bool bVerbose );
#endif

	DiagnosticSummary_t m_LastSummary;
};

// Global diagnostics accessor
CDiagnostics &GetDiagnostics();

} // namespace hl2ce

#endif // HL2CE_CE_DIAGNOSTICS_H
