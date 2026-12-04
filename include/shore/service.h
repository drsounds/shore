#pragma once
#include <string>
#include "aspect.h"

namespace shore {

/// A back-end of the application with a stable identity and a lifecycle,
/// driven by the SHServiceManager it is registered with. What a service can
/// *do* is expressed by also deriving from capability interfaces, which
/// callers select with SHServiceManager::GetServices<T>().
///
/// Give it its identity through the constructor, or derive from it and
/// override Id() and Name().
class SHService : public SHAspect {
public:
    SHService() = default;
    explicit SHService(const std::string& id) : id_(id) {}
    std::string Id() const override { return id_; }
    /// The id, unless overridden.
    std::string Name() const override { return Id(); }
    /// Optional icon shown in service-selection UI; empty for none.
    virtual std::string IconPath() const { return std::string(); }

    /// Called once, when the service is registered.
    virtual void OnCreate() {}
    /// Called by SHServiceManager::StartAll().
    virtual bool OnStart() { return true; }
    /// Called by SHServiceManager::StopAll(), and before OnDestroy().
    virtual void OnStop() {}
    /// Called once, just before the manager destroys the service.
    virtual void OnDestroy() {}
private:
    std::string id_;
};

}  // namespace shore
