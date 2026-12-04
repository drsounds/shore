#include <shore/service_manager.h>

namespace shore {

SHServiceManager::~SHServiceManager() { ShutdownAll(); }

SHService* SHServiceManager::Register(std::unique_ptr<SHService> service) {
    SHService* registered = SHBaseAspectManager<SHService>::Register(std::move(service));
    if (registered) registered->OnCreate();
    return registered;
}

void SHServiceManager::Unregister(const std::string& id) {
    if (SHService* service = Get(id)) {
        service->OnStop();
        service->OnDestroy();
    }
    SHBaseAspectManager<SHService>::Unregister(id);
}

void SHServiceManager::StartAll() {
    started_ = true;
    for (SHService* service : All()) service->OnStart();
}

void SHServiceManager::StopAll() {
    started_ = false;
    for (SHService* service : All()) service->OnStop();
}

void SHServiceManager::ShutdownAll() {
    // Newest first, so a service can still reach the ones registered before it.
    std::vector<SHService*> services = All();
    // Qualified: this also runs from the destructor, after subclasses are gone.
    for (auto it = services.rbegin(); it != services.rend(); ++it) SHServiceManager::Unregister((*it)->Id());
}

}  // namespace shore
