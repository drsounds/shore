#pragma once
#include <string>
#include <vector>
#include "aspect_manager.h"
#include "service.h"

namespace shore {

/// Owning registry of the installed services, which drives their lifecycle
/// and selects them by capability:
///
///     for (Player* p : services.GetServices<Player>()) ...
///
/// T may be SHService itself, a concrete class or any capability interface,
/// including ones that do not derive from SHService: a service is offered for
/// every interface it implements.
class SHServiceManager : public SHBaseAspectManager<SHService> {
public:
    SHServiceManager() = default;
    /// Stops and destroys every remaining service.
    ~SHServiceManager() override;

    SHServiceManager(const SHServiceManager&) = delete;
    SHServiceManager& operator=(const SHServiceManager&) = delete;

    /// Registers the service (replacing one with the same id) and calls OnCreate().
    SHService* Register(std::unique_ptr<SHService> service) override;
    /// Calls OnStop() and OnDestroy(), then destroys the service.
    void Unregister(const std::string& id) override;

    /// OnStart() on every service, in registration order.
    void StartAll();
    /// Whether StartAll() ran (and StopAll() has not since): whoever registers
    /// a service afterwards calls its OnStart() itself.
    bool IsStarted() const { return started_; }
    /// OnStop() on every service, in registration order.
    void StopAll();
    /// Stops, destroys and unregisters every service, newest first.
    void ShutdownAll();

    /// The first service exposing capability T, or nullptr.
    template <class T>
    T* GetService() const {
        for (SHService* s : All())
            if (T* t = dynamic_cast<T*>(s)) return t;
        return nullptr;
    }

    /// Every service exposing capability T, in registration order.
    template <class T>
    std::vector<T*> GetServices() const {
        std::vector<T*> result;
        for (SHService* s : All())
            if (T* t = dynamic_cast<T*>(s)) result.push_back(t);
        return result;
    }

private:
    bool started_ = false;
};

}  // namespace shore
