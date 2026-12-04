#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include "plugin_support.h"

namespace shore {

class SHServiceManager;

/// Where a plugin came from.
enum class SHPluginSource {
    Builtin,  ///< Handed to AddApplication() by the host itself.
    AppDir,   ///< A library shipped beside the application.
    External, ///< A library the user installed.
};

/// What the manager knows about one plugin.
struct SHPluginInfo {
    std::string              id;
    std::string              name;
    std::string              version;
    SHPluginSource           source = SHPluginSource::Builtin;
    std::filesystem::path    path;       ///< The library (or script); empty for Builtin.
    bool                     active = false;
    std::vector<std::string> serviceIds; ///< Services it registered while active.
};

/// Discovers plugins, loads their libraries and activates them. A plugin is a
/// shared library that exports the entry function of plugin_abi.h; the
/// com::IApplication it returns registers its contributions through a
/// recording context, so deactivating the plugin removes exactly what it
/// added.
///
/// Out of the box a plugin's services are registered with the
/// SHServiceManager given to the constructor. Applications derive from the
/// manager to adapt services to their own capability interfaces and to accept
/// features and concepts.
///
/// Used on the UI thread. Must be destroyed (or UnloadAll() called) before
/// the service manager it registers into. A subclass that overrides the
/// contribution hooks calls UnloadAll() in its own destructor.
class SHPluginManager {
public:
    struct Options {
        /// Name of the function plugin libraries export.
        std::string entrySymbol = com::kCreateApplicationSymbol;
        /// ABI version passed to it.
        std::uint32_t abiVersion = com::kAbiVersion;
        /// The application's name, for error messages.
        std::string hostName = "Shore";
    };

    explicit SHPluginManager(SHServiceManager* services = nullptr);
    SHPluginManager(SHServiceManager* services, Options options);
    virtual ~SHPluginManager();

    SHPluginManager(const SHPluginManager&) = delete;
    SHPluginManager& operator=(const SHPluginManager&) = delete;

    /// Loads and activates every plugin library directly inside `dir`
    /// (sorted by name; other files are ignored). Returns how many loaded.
    int LoadDirectory(const std::filesystem::path& dir, SHPluginSource source);

    /// Loads one library and activates its plugin. False, with a reason in
    /// `error`, when it is not a plugin of this host, was built for another
    /// ABI version or its id is already loaded.
    bool LoadPlugin(const std::filesystem::path& file, SHPluginSource source, std::string* error = nullptr);

    /// Adds a plugin that is already in the process and activates it.
    /// `source` and `path` say where it came from when it is not the host's
    /// own (a script plugin, for instance).
    bool AddApplication(com::ComPtr<com::IApplication> application, std::string* error = nullptr,
                        SHPluginSource source = SHPluginSource::Builtin,
                        const std::filesystem::path& path = std::filesystem::path());

    /// Activates or deactivates a loaded plugin. Deactivating removes its
    /// contributions; the library stays loaded. Returns false for an unknown
    /// id or when activation fails.
    bool SetEnabled(const std::string& id, bool enabled);

    std::vector<SHPluginInfo> Plugins() const;

    /// Deactivates every plugin, newest first, and unloads the libraries.
    void UnloadAll();

    /// The shared-library extension plugins have on this platform (".dll", ...).
    static const char* LibraryExtension();

protected:
    /// A plugin registers `service`. On success append the id it was
    /// registered under to plugin.serviceIds. The default wraps it in an
    /// SHService and registers that with the service manager; kNotImpl
    /// without one.
    virtual com::Result OnRegisterService(SHPluginInfo& plugin, com::IService* service);
    /// Undo of OnRegisterService, called for every id in plugin.serviceIds,
    /// newest first, when the plugin is deactivated.
    virtual void OnUnregisterService(SHPluginInfo& plugin, const std::string& serviceId);
    /// Features and concepts are not accepted unless a subclass does.
    virtual com::Result OnRegisterFeature(SHPluginInfo& plugin, com::IFeature* feature);
    virtual com::Result OnRegisterConcept(SHPluginInfo& plugin, com::IConcept* item);
    /// Called after the plugin's OnDeactivate; undo features and concepts here.
    virtual void OnDeactivated(SHPluginInfo& plugin) { (void)plugin; }

    SHServiceManager* Services() const { return services_; }

private:
    struct Entry;
    class Context;

    bool Add(com::ComPtr<com::IApplication> application, SHPluginSource source,
             const std::filesystem::path& path, void* library, std::string* error);
    Entry* Find(const std::string& id) const;
    bool Activate(Entry& entry);
    void Deactivate(Entry& entry);

    SHServiceManager*                   services_;
    Options                             options_;
    std::vector<std::unique_ptr<Entry>> entries_;
};

}  // namespace shore
