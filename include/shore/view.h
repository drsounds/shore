#pragma once
#include <cstdint>
#include "types.h"

namespace shore {

class SHDocument;
class SHFrame;
class SHCanvas;

class SHView {
public:
    virtual ~SHView();
    SHDocument* Document() const { return doc_; }
    void SetDocument(SHDocument* d);
    SHFrame* Frame() const { return frame_; }
    void Invalidate();

    virtual void OnDraw(SHCanvas& canvas) = 0;
    virtual void OnUpdate(SHView* sender, void* hint) { (void)sender; (void)hint; Invalidate(); }
    virtual void OnMouseDown(int x, int y) { (void)x; (void)y; }

    // The OS bridge: what the backend forwards from the platform window.

    /// Every pointer event. The default turns a left press into OnMouseDown().
    virtual void OnMouseEvent(const SHMouseEvent& event) {
        if (event.type == SHMouseEventType::Down && event.button == SHMouseButton::Left)
            OnMouseDown(event.x, event.y);
    }
    virtual void OnKeyDown(const SHKeyEvent& event) { (void)event; }
    /// The area the view is drawn in changed size.
    virtual void OnSize(int width, int height) { (void)width; (void)height; }
    /// A platform event the backend does not translate (see SHNativeEvent).
    /// Return true when handled; `result` is then returned to the platform.
    virtual bool OnNativeEvent(const SHNativeEvent& event, std::intptr_t& result) {
        (void)event; (void)result; return false;
    }

private:
    friend class SHFrame;
    SHDocument* doc_ = nullptr;
    SHFrame* frame_ = nullptr;
};

}  // namespace shore
