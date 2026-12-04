#include <shore/plugin_manager.h>
#include <shore/service.h>
#include <shore/service_manager.h>

#include <algorithm>
#include <cctype>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace shore {

using namespace com;
namespace fs = std::filesystem;

namespace {

// ── Shared libraries ─────────────────────────────────────────────────────────

#ifdef _WIN32
const char* const kLibraryExtension = ".dll";

void* OpenLibrary(const fs::path& file) {
    // Its own directory first, so a plugin can ship the DLLs it depends on.
    return LoadLibraryExW(fs::absolute(file).c_str(), nullptr,
                          LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
}
void CloseLibrary(void* library) { FreeLibrary(static_cast<HMODULE>(library)); }
void* FindSymbol(void* library, const char* name) {
    return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(library), name));
}
#else
#ifdef __APPLE__
const char* const kLibraryExtension = ".dylib";
#else
const char* const kLibraryExtension = ".so";
#endif

void* OpenLibrary(const fs::path& file) { return dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL); }
void CloseLibrary(void* library) { dlclose(library); }
void* FindSymbol(void* library, const char* name) { return dlsym(library, name); }
#endif

bool IsLibrary(const fs::path& file) {
    std::string ext = file.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == kLibraryExtension;
}

bool Fail(std::string* error, std::string message) {
    if (error) *error = std::move(message);
    return false;
}

/// A plugin's IService as an SHService.
class ComService final : public SHService {
public:
    explicit ComService(ComPtr<IService> service) : service_(std::move(service)) {
        id_ = getString([&](IString** o) { return service_->GetId(o); });
        name_ = getString([&](IString** o) { return service_->GetName(o); });
        if (name_.empty()) name_ = id_;
    }
    std::string Id() const override { return id_; }
    std::string Name() const override { return name_; }
    std::string IconPath() const override {
        return getString([&](IString** o) { return service_->GetIconPath(o); });
    }
    void OnCreate() override { service_->OnCreate(); }
    bool OnStart() override { return succeeded(service_->OnStart()); }
    void OnStop() override { service_->OnStop(); }
    void OnDestroy() override { service_->OnDestroy(); }
private:
    ComPtr<IService> service_;
    std::string id_, name_;
};

} // namespace

// ── Entry ────────────────────────────────────────────────────────────────────

struct SHPluginManager::Entry {
    SHPluginInfo         info;
    ComPtr<IApplication> application;
    void*                library = nullptr; // null for Builtin
};

// ── The recording context ────────────────────────────────────────────────────

class SHPluginManager::Context final : public ComObject<IApplicationContext> {
public:
    Context(SHPluginManager* manager, Entry* entry) : manager_(manager), entry_(entry) {}

    /// After OnActivate returned: a plugin that kept the context gets errors.
    void Close() {
        manager_ = nullptr;
        entry_ = nullptr;
    }

    Result SHORE_CALL GetApplicationId(IString** out) override {
        if (!entry_) return kFail;
        return returnString(entry_->info.id, out);
    }
    Result SHORE_CALL RegisterService(IService* service) override {
        if (!manager_) return kFail;
        if (!service) return kPointer;
        return manager_->OnRegisterService(entry_->info, service);
    }
    Result SHORE_CALL RegisterFeature(IFeature* feature) override {
        if (!manager_) return kFail;
        if (!feature) return kPointer;
        return manager_->OnRegisterFeature(entry_->info, feature);
    }
    Result SHORE_CALL RegisterConcept(IConcept* item) override {
        if (!manager_) return kFail;
        if (!item) return kPointer;
        return manager_->OnRegisterConcept(entry_->info, item);
    }

private:
    SHPluginManager* manager_;
    Entry*           entry_;
};

// ── SHPluginManager ──────────────────────────────────────────────────────────

SHPluginManager::SHPluginManager(SHServiceManager* services) : SHPluginManager(services, Options()) {}

SHPluginManager::SHPluginManager(SHServiceManager* services, Options options)
    : services_(services), options_(std::move(options)) {}

SHPluginManager::~SHPluginManager() { UnloadAll(); }

const char* SHPluginManager::LibraryExtension() { return kLibraryExtension; }

int SHPluginManager::LoadDirectory(const fs::path& dir, SHPluginSource source) {
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return 0;

    std::vector<fs::path> files;
    for (const fs::directory_entry& item : fs::directory_iterator(dir, ec)) {
        if (item.is_regular_file(ec) && IsLibrary(item.path())) files.push_back(item.path());
    }
    std::sort(files.begin(), files.end());

    int loaded = 0;
    for (const fs::path& file : files)
        if (LoadPlugin(file, source)) ++loaded;
    return loaded;
}

bool SHPluginManager::LoadPlugin(const fs::path& file, SHPluginSource source, std::string* error) {
    void* library = OpenLibrary(file);
    if (!library) return Fail(error, "The library could not be loaded");

    auto create = reinterpret_cast<CreateApplicationFn>(FindSymbol(library, options_.entrySymbol.c_str()));
    if (!create) {
        CloseLibrary(library);
        return Fail(error, "Not a " + options_.hostName + " plugin");
    }

    ComPtr<IApplication> application;
    if (failed(create(options_.abiVersion, application.put())) || !application) {
        application.reset();
        CloseLibrary(library);
        return Fail(error, "The plugin was built for another version of " + options_.hostName);
    }

    if (!Add(std::move(application), source, file, library, error)) {
        // Add() released the application; nothing of the library is in use.
        CloseLibrary(library);
        return false;
    }
    return true;
}

bool SHPluginManager::AddApplication(ComPtr<IApplication> application, std::string* error,
                                     SHPluginSource source, const fs::path& path) {
    return Add(std::move(application), source, path, nullptr, error);
}

bool SHPluginManager::Add(ComPtr<IApplication> application, SHPluginSource source, const fs::path& path,
                          void* library, std::string* error) {
    if (!application) return Fail(error, "No application");

    auto entry = std::make_unique<Entry>();
    entry->info.id = getString([&](IString** o) { return application->GetId(o); });
    if (entry->info.id.empty()) return Fail(error, "The plugin has no id");
    if (Find(entry->info.id)) return Fail(error, "A plugin with the id " + entry->info.id + " is already loaded");

    entry->info.name = getString([&](IString** o) { return application->GetName(o); });
    if (entry->info.name.empty()) entry->info.name = entry->info.id;
    entry->info.version = getString([&](IString** o) { return application->GetVersion(o); });
    if (entry->info.version.empty()) entry->info.version = "0.0.0";
    entry->info.source = source;
    entry->info.path = path;
    entry->application = std::move(application);
    entry->library = library;

    if (!Activate(*entry)) {
        entry->library = nullptr; // the caller closes it
        return Fail(error, "The plugin failed to activate");
    }
    entries_.push_back(std::move(entry));
    return true;
}

SHPluginManager::Entry* SHPluginManager::Find(const std::string& id) const {
    for (const auto& entry : entries_)
        if (entry->info.id == id) return entry.get();
    return nullptr;
}

bool SHPluginManager::Activate(Entry& entry) {
    if (entry.info.active) return true;

    auto context = make<Context>(this, &entry);
    const Result result = entry.application->OnActivate(context.get());
    context->Close();

    entry.info.active = true;
    if (failed(result)) {
        Deactivate(entry); // undo what it registered before failing
        return false;
    }
    return true;
}

void SHPluginManager::Deactivate(Entry& entry) {
    if (!entry.info.active) return;
    // Newest first, mirroring registration.
    const std::vector<std::string> serviceIds = entry.info.serviceIds;
    for (auto it = serviceIds.rbegin(); it != serviceIds.rend(); ++it) OnUnregisterService(entry.info, *it);
    entry.info.serviceIds.clear();
    entry.application->OnDeactivate();
    OnDeactivated(entry.info);
    entry.info.active = false;
}

Result SHPluginManager::OnRegisterService(SHPluginInfo& plugin, IService* service) {
    if (!services_) return kNotImpl;
    std::unique_ptr<SHService> adapter(new ComService(ComPtr<IService>(service)));
    const std::string id = adapter->Id();
    if (id.empty()) return kInvalidArg;
    // A plugin may not replace a service that is already there.
    if (services_->Get(id)) return kFail;
    SHService* registered = services_->Register(std::move(adapter));
    if (!registered) return kFail;
    plugin.serviceIds.push_back(id);
    if (services_->IsStarted()) registered->OnStart();
    return kOk;
}

void SHPluginManager::OnUnregisterService(SHPluginInfo& plugin, const std::string& serviceId) {
    (void)plugin;
    if (services_) services_->Unregister(serviceId); // OnStop, OnDestroy, then releases the plugin's object
}

Result SHPluginManager::OnRegisterFeature(SHPluginInfo& plugin, IFeature* feature) {
    (void)plugin;
    (void)feature;
    return kNotImpl;
}

Result SHPluginManager::OnRegisterConcept(SHPluginInfo& plugin, IConcept* item) {
    (void)plugin;
    (void)item;
    return kNotImpl;
}

bool SHPluginManager::SetEnabled(const std::string& id, bool enabled) {
    Entry* entry = Find(id);
    if (!entry) return false;
    if (enabled) return Activate(*entry);
    Deactivate(*entry);
    return true;
}

std::vector<SHPluginInfo> SHPluginManager::Plugins() const {
    std::vector<SHPluginInfo> result;
    result.reserve(entries_.size());
    for (const auto& entry : entries_) result.push_back(entry->info);
    return result;
}

void SHPluginManager::UnloadAll() {
    std::vector<void*> libraries;
    for (auto it = entries_.rbegin(); it != entries_.rend(); ++it) {
        Entry& entry = **it;
        Deactivate(entry);
        entry.application.reset();
        if (entry.library) libraries.push_back(entry.library);
    }
    entries_.clear();
    // Last: by now no object of any plugin is referenced by the host.
    for (void* library : libraries) CloseLibrary(library);
}

}  // namespace shore
