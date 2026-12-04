// Aspects and their managers: features, concepts, services and plugins.
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <shore/shore.h>
#include "test_architecture.h"
using namespace shore;

#define CHECK(x) do { if (!(x)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); std::exit(1); } } while (0)

namespace {

std::vector<std::string> g_log;

struct Provider : SHAspect {
    explicit Provider(std::string id) : id(std::move(id)) {}
    std::string Id() const override { return id; }
    std::string Name() const override { return "Provider " + id; }
    void OnRegister(SHAspectManagerBase&) override { ++registrations; }
    std::string id;
    int registrations = 0;
};

struct Features : SHFeatureManager {
    void OnFeatureRegistered(SHFeature& f) override { g_log.push_back("+" + f.Id()); }
    void OnFeatureUnregistering(SHFeature& f) override { g_log.push_back("-" + f.Id()); }
};

struct LibraryConcept : SHConcept {
    LibraryConcept() : SHConcept("library", "Library") {}
    void OnActivate(SHConceptContext& ctx) override {
        g_log.push_back("activate " + ctx.ConceptId());
        ctx.RegisterFeature(std::unique_ptr<SHFeature>(new SHFeature("artists", "Artists")));
        ctx.RegisterFeature(std::unique_ptr<SHFeature>(new SHFeature("albums", "Albums")));
    }
    void OnDeactivate() override { g_log.push_back("deactivate"); }
};

struct Playable {
    virtual ~Playable() = default;
    virtual int Play() = 0;
};

struct Player : SHService, Playable {
    explicit Player(const std::string& id) : SHService(id) {}
    void OnCreate() override { g_log.push_back(Id() + " create"); }
    bool OnStart() override { g_log.push_back(Id() + " start"); return true; }
    void OnStop() override { g_log.push_back(Id() + " stop"); }
    void OnDestroy() override { g_log.push_back(Id() + " destroy"); }
    int Play() override { return 7; }
};

struct PluginService final : com::ComObject<com::IService> {
    com::Result SHORE_CALL GetId(com::IString** out) override { return com::returnString("plugin.service", out); }
    com::Result SHORE_CALL GetName(com::IString** out) override { return com::returnString("Plugin service", out); }
    com::Result SHORE_CALL GetIconPath(com::IString**) override { return com::kFalse; }
    com::Result SHORE_CALL OnCreate() override { g_log.push_back("com create"); return com::kOk; }
    com::Result SHORE_CALL OnStart() override { g_log.push_back("com start"); return com::kOk; }
    com::Result SHORE_CALL OnStop() override { g_log.push_back("com stop"); return com::kOk; }
    com::Result SHORE_CALL OnDestroy() override { g_log.push_back("com destroy"); return com::kOk; }
};

struct Plugin final : com::ComObject<com::IApplication> {
    com::Result SHORE_CALL GetId(com::IString** out) override { return com::returnString("com.example.plugin", out); }
    com::Result SHORE_CALL GetName(com::IString** out) override { return com::returnString("Example", out); }
    com::Result SHORE_CALL GetVersion(com::IString** out) override { return com::returnString("1.2.3", out); }
    com::Result SHORE_CALL OnActivate(com::IApplicationContext* context) override {
        auto service = com::make<PluginService>();
        featureResult = context->RegisterFeature(nullptr);
        return context->RegisterService(service.get());
    }
    com::Result SHORE_CALL OnDeactivate() override { g_log.push_back("plugin deactivate"); return com::kOk; }
    com::Result featureResult = com::kOk;
};

}  // namespace

void TestArchitecture() {
    // Aspects: registered once, replaced by id, kept in registration order.
    {
        SHBaseAspectManager<Provider> providers;
        Provider* a = providers.Register(std::unique_ptr<Provider>(new Provider("a")));
        providers.Register(std::unique_ptr<Provider>(new Provider("b")));
        CHECK(a && a->registrations == 1 && providers.All().size() == 2);
        CHECK(providers.Get("b") && providers.Get("b")->Name() == "Provider b" && !providers.Get("c"));
        Provider* replacement = providers.Register(std::unique_ptr<Provider>(new Provider("a")));
        CHECK(providers.All().size() == 2 && providers.All()[1] == replacement);
        providers.Unregister("b");
        CHECK(providers.All().size() == 1 && !providers.Register(nullptr));
    }

    // Features and concepts: a concept's contributions are undone with it.
    {
        g_log.clear();
        Features features;
        {
            SHConceptManager concepts(&features);
            features.Register(std::unique_ptr<SHFeature>(new SHFeature("start", "Start")));
            concepts.Register(std::unique_ptr<SHConcept>(new LibraryConcept));
            CHECK(features.All().size() == 3 && features.Get("albums"));
            concepts.Unregister("library");
            CHECK(features.All().size() == 1 && features.Get("start"));
            const std::vector<std::string> expected = {
                "+start", "activate library", "+artists", "+albums", "deactivate", "-albums", "-artists"};
            CHECK(g_log == expected);
            concepts.Register(std::unique_ptr<SHConcept>(new LibraryConcept));
            g_log.clear();
        }
        // Tearing the manager down deactivates but leaves the features alone.
        CHECK(g_log.size() == 1 && g_log[0] == "deactivate" && features.All().size() == 3);
    }

    // Services: lifecycle and lookup by capability.
    {
        g_log.clear();
        {
            SHServiceManager services;
            services.Register(std::unique_ptr<SHService>(new Player("one")));
            services.Register(std::unique_ptr<SHService>(new SHService("plain")));
            CHECK(!services.IsStarted());
            services.StartAll();
            CHECK(services.IsStarted() && services.GetServices<Playable>().size() == 1);
            CHECK(services.GetService<Playable>()->Play() == 7 && services.GetServices<SHService>().size() == 2);
            CHECK(services.Get("plain")->Name() == "plain");
        }
        const std::vector<std::string> expected = {"one create", "one start", "one stop", "one destroy"};
        CHECK(g_log == expected);
    }

    // Plugins: contributions are recorded and removed on deactivation.
    {
        g_log.clear();
        SHServiceManager services;
        services.StartAll();
        SHPluginManager plugins(&services);
        auto plugin = com::make<Plugin>();
        std::string error;
        CHECK(plugins.AddApplication(com::ComPtr<com::IApplication>(plugin.get()), &error));
        CHECK(plugin->featureResult == com::kPointer);
        CHECK(!plugins.AddApplication(com::ComPtr<com::IApplication>(plugin.get()), &error) && !error.empty());
        std::vector<SHPluginInfo> infos = plugins.Plugins();
        CHECK(infos.size() == 1 && infos[0].id == "com.example.plugin" && infos[0].version == "1.2.3");
        CHECK(infos[0].active && infos[0].serviceIds.size() == 1 && infos[0].source == SHPluginSource::Builtin);
        CHECK(services.Get("plugin.service") && services.Get("plugin.service")->Name() == "Plugin service");
        CHECK(plugins.SetEnabled("com.example.plugin", false) && !services.Get("plugin.service"));
        CHECK(!plugins.Plugins()[0].active && !plugins.SetEnabled("missing", true));
        CHECK(plugins.SetEnabled("com.example.plugin", true) && services.Get("plugin.service"));
        CHECK(plugins.LoadDirectory("no-such-directory", SHPluginSource::External) == 0);
        CHECK(!plugins.LoadPlugin("no-such-library", SHPluginSource::External, &error));
        plugins.UnloadAll();
        CHECK(plugins.Plugins().empty() && services.All().empty());
        const std::vector<std::string> expected = {
            "com create", "com start", "com stop", "com destroy", "plugin deactivate",
            "com create", "com start", "com stop", "com destroy", "plugin deactivate"};
        CHECK(g_log == expected);
    }
}
