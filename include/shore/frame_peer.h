#pragma once

#include <string>
#include "types.h"

namespace shore {

class SHPanel;
class SHToolBar;

class SHFramePeer {
public:
    virtual ~SHFramePeer() = default;
    virtual void SetTitle(const std::string& title) = 0;
    virtual void SetStatusText(const std::string& text) = 0;
    virtual void AddMenuItem(const std::string& menu, const std::string& label, int id) = 0;
    virtual void SetToolBar(const SHToolBar& toolbar) = 0;
    virtual void AddPanel(const SHPanel&) {}
    virtual void Show(bool show) = 0;
    virtual void Invalidate() = 0;

    // The OS bridge. Optional: a backend implements what its platform has.

    /// The platform window (HWND, NSWindow*, wxWindow*, ...), or null.
    virtual void* NativeHandle() const { return nullptr; }
    /// Asks the window to close, as its close button does.
    virtual void Close() {}
    /// Shows this pointer over the view until it is changed again.
    virtual void SetCursor(SHCursor cursor) { (void)cursor; }
    /// Current size of the area the view is drawn in; false when unknown.
    virtual bool ViewSize(int& width, int& height) const { (void)width; (void)height; return false; }
};

}  // namespace shore
