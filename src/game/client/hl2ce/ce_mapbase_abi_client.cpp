//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Client-side RecvTable receivers for [ABI-GATED] Mapbase networked
//          entities, wrapped strictly in `#if defined( HL2CE ) && HL2CE_SAVE_ABI_EXTENDED`
//          so stock HL2CE_SAVE_ABI_EXTENDED=0 builds preserve 100% stock
//          TF2/MP x64 RecvTable compatibility.
//
//=============================================================================//

#include "cbase.h"
#include "ce_config.h"

#if defined( HL2CE ) && HL2CE_SAVE_ABI_EXTENDED

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

//-----------------------------------------------------------------------------
// 1. C_EnvDOFController
//-----------------------------------------------------------------------------
class C_EnvDOFController : public C_BaseEntity
{
	DECLARE_CLASS( C_EnvDOFController, C_BaseEntity );
	DECLARE_CLIENTCLASS();
public:
	bool  m_bDOFEnabled;
	float m_flNearBlurDepth;
	float m_flNearFocusDepth;
	float m_flFarFocusDepth;
	float m_flFarBlurDepth;
	float m_flNearBlurRadius;
	float m_flFarBlurRadius;
};

IMPLEMENT_CLIENTCLASS_DT( C_EnvDOFController, DT_EnvDOFController, CEnvDOFController )
	RecvPropInt( RECVINFO( m_bDOFEnabled ) ),
	RecvPropFloat( RECVINFO( m_flNearBlurDepth ) ),
	RecvPropFloat( RECVINFO( m_flNearFocusDepth ) ),
	RecvPropFloat( RECVINFO( m_flFarFocusDepth ) ),
	RecvPropFloat( RECVINFO( m_flFarBlurDepth ) ),
	RecvPropFloat( RECVINFO( m_flNearBlurRadius ) ),
	RecvPropFloat( RECVINFO( m_flFarBlurRadius ) ),
END_RECV_TABLE()

//-----------------------------------------------------------------------------
// 2. C_GlobalLight
//-----------------------------------------------------------------------------
class C_GlobalLight : public C_BaseEntity
{
	DECLARE_CLASS( C_GlobalLight, C_BaseEntity );
	DECLARE_CLIENTCLASS();
public:
	bool  m_bEnabled;
	float m_flSunDistance;
	float m_flFOV;
	float m_flNearZ;
	float m_flNorthOffset;
};

IMPLEMENT_CLIENTCLASS_DT( C_GlobalLight, DT_GlobalLight, CGlobalLight )
	RecvPropInt( RECVINFO( m_bEnabled ) ),
	RecvPropFloat( RECVINFO( m_flSunDistance ) ),
	RecvPropFloat( RECVINFO( m_flFOV ) ),
	RecvPropFloat( RECVINFO( m_flNearZ ) ),
	RecvPropFloat( RECVINFO( m_flNorthOffset ) ),
END_RECV_TABLE()

//-----------------------------------------------------------------------------
// 3. C_PostProcessController
//-----------------------------------------------------------------------------
class C_PostProcessController : public C_BaseEntity
{
	DECLARE_CLASS( C_PostProcessController, C_BaseEntity );
	DECLARE_CLIENTCLASS();
public:
	bool  m_bMaster;
	float m_flLocalContrastStrength;
	float m_flVignetteStart;
	float m_flVignetteEnd;
	float m_flGrainStrength;
};

IMPLEMENT_CLIENTCLASS_DT( C_PostProcessController, DT_PostProcessController, CPostProcessController )
	RecvPropInt( RECVINFO( m_bMaster ) ),
	RecvPropFloat( RECVINFO( m_flLocalContrastStrength ) ),
	RecvPropFloat( RECVINFO( m_flVignetteStart ) ),
	RecvPropFloat( RECVINFO( m_flVignetteEnd ) ),
	RecvPropFloat( RECVINFO( m_flGrainStrength ) ),
END_RECV_TABLE()

//-----------------------------------------------------------------------------
// 4. C_PointGlow
//-----------------------------------------------------------------------------
class C_PointGlow : public C_BaseEntity
{
	DECLARE_CLASS( C_PointGlow, C_BaseEntity );
	DECLARE_CLIENTCLASS();
public:
	bool    m_bEnabled;
	EHANDLE m_hGlowTarget;
};

IMPLEMENT_CLIENTCLASS_DT( C_PointGlow, DT_PointGlow, CPointGlow )
	RecvPropInt( RECVINFO( m_bEnabled ) ),
	RecvPropEHandle( RECVINFO( m_hGlowTarget ) ),
END_RECV_TABLE()

//-----------------------------------------------------------------------------
// 5. C_VGuiTextDisplay
//-----------------------------------------------------------------------------
class C_VGuiTextDisplay : public C_BaseEntity
{
	DECLARE_CLASS( C_VGuiTextDisplay, C_BaseEntity );
	DECLARE_CLIENTCLASS();
public:
	bool m_bEnabled;
	char m_szDisplayText[256];
};

IMPLEMENT_CLIENTCLASS_DT( C_VGuiTextDisplay, DT_VGuiTextDisplay, CVGuiTextDisplay )
	RecvPropInt( RECVINFO( m_bEnabled ) ),
	RecvPropString( RECVINFO( m_szDisplayText ) ),
END_RECV_TABLE()

#endif // HL2CE && HL2CE_SAVE_ABI_EXTENDED
