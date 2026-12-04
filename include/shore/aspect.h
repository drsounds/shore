#pragma once
#include <string>

namespace shore {

/// Untyped base of every aspect manager, handed to SHAspect::OnRegister().
class SHAspectManagerBase {
public:
    virtual ~SHAspectManagerBase() = default;
};

/// Anything pluggable (a feature, a concept, a service, a search provider, ...)
/// has a stable identity and is told when it is registered with its manager.
class SHAspect {
public:
    virtual ~SHAspect() = default;

    /// Stable id, unique among the aspects of one manager.
    virtual std::string Id() const = 0;
    /// Name shown to the user.
    virtual std::string Name() const = 0;

    /// Called once by the manager the aspect was registered with.
    virtual void OnRegister(SHAspectManagerBase& manager) { (void)manager; }
};

}  // namespace shore
