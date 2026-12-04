#pragma once
// The Shore plugin ABI: COM interfaces through which an externally loaded
// library contributes services, features and concepts to a Shore application.
// They are the COM counterparts of the native classes:
//
//     SHAspect    <->  IAspect
//     SHService   <->  IService
//     SHFeature   <->  IFeature
//     SHConcept   <->  IConcept
//     the plugin  <->  IApplication
//
// This header is self-contained (no STL, no other Shore header), so a plugin
// needs nothing else; <shore/plugin_support.h> adds optional helpers.
// Applications extend the contract with capability interfaces of their own
// (playback, sign-in, ...), which a plugin's objects answer through
// QueryInterface.
//
// COM rules that apply:
//   * IUnknown here is binary compatible with the Windows IUnknown: same
//     vtable order, same IID, stdcall, so an object may implement both.
//   * Every method returns a Result (an HRESULT). Never throw across it.
//   * Out parameters that are interfaces are returned AddRef'ed; the caller
//     Releases them. In parameters are only borrowed: AddRef to keep one.
//   * Strings are UTF-8. `const char*` in parameters are valid for the call
//     only; strings going out are IString objects.
//
// Threading: the host calls IApplication and lifecycle methods on its UI
// thread.

#include <stdint.h>

#if defined(_WIN32)
#define SHORE_CALL __stdcall
#define SHORE_PLUGIN_EXPORT extern "C" __declspec(dllexport)
#else
#define SHORE_CALL
#define SHORE_PLUGIN_EXPORT extern "C" __attribute__((visibility("default")))
#endif

namespace shore {
namespace com {

/// Bumped on every incompatible change of this header. The host passes its
/// own to the plugin's entry function; a plugin built for another one fails.
constexpr uint32_t kAbiVersion = 1;

/// An HRESULT: negative values are failures.
using Result = int32_t;
constexpr Result kOk          = 0;                               // S_OK
constexpr Result kFalse       = 1;                               // S_FALSE: fine, but nothing to return
constexpr Result kNotImpl     = static_cast<Result>(0x80004001); // E_NOTIMPL
constexpr Result kNoInterface = static_cast<Result>(0x80004002); // E_NOINTERFACE
constexpr Result kPointer     = static_cast<Result>(0x80004003); // E_POINTER
constexpr Result kFail        = static_cast<Result>(0x80004005); // E_FAIL
constexpr Result kInvalidArg  = static_cast<Result>(0x80070057); // E_INVALIDARG

constexpr bool succeeded(Result r) { return r >= 0; }
constexpr bool failed(Result r) { return r < 0; }

/// Same layout as the Windows GUID.
struct Guid {
    uint32_t data1;
    uint16_t data2;
    uint16_t data3;
    uint8_t  data4[8];
};

constexpr bool operator==(const Guid& a, const Guid& b) {
    return a.data1 == b.data1 && a.data2 == b.data2 && a.data3 == b.data3 &&
           a.data4[0] == b.data4[0] && a.data4[1] == b.data4[1] && a.data4[2] == b.data4[2] &&
           a.data4[3] == b.data4[3] && a.data4[4] == b.data4[4] && a.data4[5] == b.data4[5] &&
           a.data4[6] == b.data4[6] && a.data4[7] == b.data4[7];
}
constexpr bool operator!=(const Guid& a, const Guid& b) { return !(a == b); }

inline constexpr Guid IID_IUnknown{0x00000000, 0x0000, 0x0000, {0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46}};
inline constexpr Guid IID_IString{0x56c238d5, 0x9ec7, 0x4ea2, {0x9e, 0xbd, 0x27, 0x53, 0xf1, 0x55, 0x1a, 0xc9}};
inline constexpr Guid IID_IAspect{0xe829ebef, 0x668d, 0x4d1f, {0xa7, 0x73, 0xdd, 0xb8, 0xf8, 0x0f, 0xfa, 0xdb}};
inline constexpr Guid IID_IService{0xf99f1dde, 0xdcdc, 0x46c0, {0xa6, 0x8b, 0xbe, 0xd0, 0x18, 0xf5, 0xbe, 0xb7}};
inline constexpr Guid IID_IFeature{0x88ec763d, 0xe71c, 0x47be, {0x95, 0xc6, 0xda, 0xb7, 0x85, 0x16, 0x85, 0x71}};
inline constexpr Guid IID_IConcept{0x0373e8b4, 0x8582, 0x4490, {0xbc, 0xab, 0x5c, 0x6b, 0x9c, 0xaf, 0x3c, 0x17}};
inline constexpr Guid IID_IConceptContext{0xc9beb373, 0x6f92, 0x4401, {0xbb, 0x90, 0x14, 0xfb, 0x5f, 0x4c, 0x61, 0x67}};
inline constexpr Guid IID_IApplication{0xc3f0a4ff, 0x8969, 0x4e41, {0x87, 0x26, 0x6b, 0x49, 0x9a, 0xda, 0xbe, 0xea}};
inline constexpr Guid IID_IApplicationContext{0xb8797ef9, 0x8cd8, 0x4d9d, {0x81, 0x42, 0xb2, 0x53, 0xc7, 0xf4, 0xc0, 0x66}};

// ── Foundation ───────────────────────────────────────────────────────────────

struct IUnknown {
    virtual Result   SHORE_CALL QueryInterface(const Guid& iid, void** out) = 0;
    virtual uint32_t SHORE_CALL AddRef() = 0;
    virtual uint32_t SHORE_CALL Release() = 0;
};

/// An immutable UTF-8 string, owned by whoever made it.
struct IString : IUnknown {
    /// Null-terminated; valid until the string is released.
    virtual const char* SHORE_CALL Data() = 0;
    virtual uint32_t    SHORE_CALL Size() = 0;
};

// ── SHAspect ─────────────────────────────────────────────────────────────────

struct IAspect : IUnknown {
    /// Stable id, unique among aspects of the same kind (e.g. "acme.stream").
    virtual Result SHORE_CALL GetId(IString** out) = 0;
    virtual Result SHORE_CALL GetName(IString** out) = 0;
};

// ── SHService ────────────────────────────────────────────────────────────────

struct IService : IAspect {
    /// kFalse for no icon.
    virtual Result SHORE_CALL GetIconPath(IString** out) = 0;
    virtual Result SHORE_CALL OnCreate() = 0;
    virtual Result SHORE_CALL OnStart() = 0;
    virtual Result SHORE_CALL OnStop() = 0;
    virtual Result SHORE_CALL OnDestroy() = 0;
};

// ── SHFeature and SHConcept ──────────────────────────────────────────────────

struct IFeature : IAspect {
    virtual Result SHORE_CALL GetNavigationNodeCount(uint32_t* out) = 0;
    /// One navigation entry: the section it goes in, its title, the URI it
    /// navigates to and an icon path (may be empty).
    virtual Result SHORE_CALL GetNavigationNode(uint32_t index, IString** outSection, IString** outTitle,
                                                IString** outUri, IString** outIconPath) = 0;
};

struct IConceptContext : IUnknown {
    virtual Result SHORE_CALL GetConceptId(IString** out) = 0;
    virtual Result SHORE_CALL RegisterFeature(IFeature* feature) = 0;
};

struct IConcept : IAspect {
    virtual Result SHORE_CALL GetIconPath(IString** out) = 0;
    virtual Result SHORE_CALL OnActivate(IConceptContext* context) = 0;
    virtual Result SHORE_CALL OnDeactivate() = 0;
};

// ── The plugin ───────────────────────────────────────────────────────────────

/// Registration surface handed to IApplication::OnActivate. The host records
/// every contribution and removes it again when the plugin is deactivated.
/// Valid during OnActivate only. A host returns kNotImpl for the kinds of
/// contribution it does not accept.
struct IApplicationContext : IUnknown {
    /// Id of the plugin being activated.
    virtual Result SHORE_CALL GetApplicationId(IString** out) = 0;
    /// Adds the service to the host's service manager (OnCreate, then OnStart
    /// once services run). Fails when the id is already taken.
    virtual Result SHORE_CALL RegisterService(IService* service) = 0;
    virtual Result SHORE_CALL RegisterFeature(IFeature* feature) = 0;
    virtual Result SHORE_CALL RegisterConcept(IConcept* concept_) = 0;
};

/// A plugin's entry object. GetId() is its identity, a reverse-DNS name such
/// as "com.acme.stream".
struct IApplication : IAspect {
    virtual Result SHORE_CALL GetVersion(IString** out) = 0;
    /// Register the plugin's contributions through `context`.
    virtual Result SHORE_CALL OnActivate(IApplicationContext* context) = 0;
    /// Release what OnActivate acquired. The host has already removed and
    /// released everything registered through the context.
    virtual Result SHORE_CALL OnDeactivate() = 0;
};

/// Signature of the one function a plugin library exports. Its name is the
/// host's choice (SHPluginManager::Options::entrySymbol); the default is
/// "ShoreCreateApplication":
///
///     SHORE_PLUGIN_EXPORT shore::com::Result
///     ShoreCreateApplication(uint32_t abiVersion, shore::com::IApplication** out);
///
/// It returns kFail when abiVersion is not the one it was built for, else a
/// new IApplication. (Plain C calling convention, so the exported name is
/// never decorated.)
using CreateApplicationFn = Result (*)(uint32_t abiVersion, IApplication** out);
constexpr const char* kCreateApplicationSymbol = "ShoreCreateApplication";

} // namespace com
} // namespace shore
