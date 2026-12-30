//========= Half-Life 2: Community Edition (HL2:CE) ===========================//
//
// Purpose: Dual-backend abstraction interface selecting between:
//          - HL2CE_ENGINE_NATIVE == 0 : sdk_workaround/ (Source SDK 2013 MP x64
//                                       + 4Rock4 Episodic fixes)
//          - HL2CE_ENGINE_NATIVE == 1 : engine_native/  (native engine hooks)
//
//=============================================================================//

#ifndef HL2CE_CE_BACKEND_H
#define HL2CE_CE_BACKEND_H
#ifdef _WIN32
#pragma once
#endif

#include "tier0/platform.h"

//-----------------------------------------------------------------------------
// Compile-time backend selection
//   0 = sdk_workaround/ (default for Source SDK 2013 MP x64 + 4Rock4 fixes)
//   1 = engine_native/  (future/licensed native engine integration)
//-----------------------------------------------------------------------------
#ifndef HL2CE_ENGINE_NATIVE
#define HL2CE_ENGINE_NATIVE 0
#endif

#if HL2CE_ENGINE_NATIVE
#define HL2CE_BACKEND_ENGINE_NATIVE 1
#define HL2CE_BACKEND_SDK_WORKAROUND 0
#define HL2CE_BACKEND_DIR "engine_native"
#else
#define HL2CE_BACKEND_ENGINE_NATIVE 0
#define HL2CE_BACKEND_SDK_WORKAROUND 1
#define HL2CE_BACKEND_DIR "sdk_workaround"
#endif

// Helper macros for routing backend-specific header includes
#define HL2CE_STRINGIFY_IMPL( x ) #x
#define HL2CE_STRINGIFY( x ) HL2CE_STRINGIFY_IMPL( x )

#if HL2CE_ENGINE_NATIVE
#define HL2CE_BACKEND_HEADER( file ) HL2CE_STRINGIFY( engine_native/file )
#else
#define HL2CE_BACKEND_HEADER( file ) HL2CE_STRINGIFY( sdk_workaround/file )
#endif

namespace hl2ce
{

//-----------------------------------------------------------------------------
// Backend mode identifier (fixed-width for x64 ABI & .sav header stability)
//-----------------------------------------------------------------------------
enum EBackendMode : uint32
{
	BACKEND_SDK_WORKAROUND = 0u,
	BACKEND_ENGINE_NATIVE  = 1u,
};

//-----------------------------------------------------------------------------
// Capability flags advertised by the active backend
//-----------------------------------------------------------------------------
enum EBackendCapabilities : uint32
{
	BACKEND_CAP_NONE                     = 0u,
	BACKEND_CAP_PHYS_RESTORE_ADAPTER     = ( 1u << 0 ), // 4Rock4 VPhysics reference remapping adapter
	BACKEND_CAP_LOCAL_TRANSFER_PATCH     = ( 1u << 1 ), // SDK 2013 MP x64 LocalTransfer workaround
	BACKEND_CAP_NATIVE_PHYS_RESTORE      = ( 1u << 2 ), // Native engine x64 VPhysics save/restore
	BACKEND_CAP_NATIVE_LOCAL_TRANSFER    = ( 1u << 3 ), // Native engine x64 LocalTransfer
	BACKEND_CAP_NATIVE_LIGHTSTYLES       = ( 1u << 4 ), // Native engine lightstyle/projected extensions
	BACKEND_CAP_NATIVE_IO_HOOKS          = ( 1u << 5 ), // Native engine entity I/O hooks
};

//-----------------------------------------------------------------------------
// Abstract dual-backend interface
//-----------------------------------------------------------------------------
abstract_class ICEBackend
{
public:
	virtual ~ICEBackend() {}

	virtual EBackendMode GetMode() const = 0;
	virtual const char *GetName() const = 0;
	virtual const char *GetDirectoryName() const = 0;
	virtual uint32 GetCapabilities() const = 0;

	bool HasCapability( uint32 nCapFlag ) const
	{
		return ( GetCapabilities() & nCapFlag ) != 0u;
	}

	bool IsEngineNative() const
	{
		return GetMode() == BACKEND_ENGINE_NATIVE;
	}

	bool IsSDKWorkaround() const
	{
		return GetMode() == BACKEND_SDK_WORKAROUND;
	}
};

//-----------------------------------------------------------------------------
// Default backend implementations (sdk_workaround vs engine_native)
//-----------------------------------------------------------------------------
#if HL2CE_ENGINE_NATIVE

class CEngineNativeBackend final : public ICEBackend
{
public:
	virtual EBackendMode GetMode() const OVERRIDE { return BACKEND_ENGINE_NATIVE; }
	virtual const char *GetName() const OVERRIDE { return "engine_native"; }
	virtual const char *GetDirectoryName() const OVERRIDE { return HL2CE_BACKEND_DIR; }
	virtual uint32 GetCapabilities() const OVERRIDE
	{
		return BACKEND_CAP_NATIVE_PHYS_RESTORE |
			   BACKEND_CAP_NATIVE_LOCAL_TRANSFER |
			   BACKEND_CAP_NATIVE_LIGHTSTYLES |
			   BACKEND_CAP_NATIVE_IO_HOOKS;
	}
};

#else

class CSDKWorkaroundBackend final : public ICEBackend
{
public:
	virtual EBackendMode GetMode() const OVERRIDE { return BACKEND_SDK_WORKAROUND; }
	virtual const char *GetName() const OVERRIDE { return "sdk_workaround"; }
	virtual const char *GetDirectoryName() const OVERRIDE { return HL2CE_BACKEND_DIR; }
	virtual uint32 GetCapabilities() const OVERRIDE
	{
		return BACKEND_CAP_PHYS_RESTORE_ADAPTER |
			   BACKEND_CAP_LOCAL_TRANSFER_PATCH;
	}
};

#endif

//-----------------------------------------------------------------------------
// Accessor for the active compile-time backend singleton
//-----------------------------------------------------------------------------
inline const ICEBackend &GetBackend()
{
#if HL2CE_ENGINE_NATIVE
	static const CEngineNativeBackend s_Backend;
#else
	static const CSDKWorkaroundBackend s_Backend;
#endif
	return s_Backend;
}

} // namespace hl2ce

#endif // HL2CE_CE_BACKEND_H
