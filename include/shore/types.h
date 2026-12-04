#pragma once
#include <cstdint>
#include <string>

namespace shore {

class SHApp;
class SHDocument;
class SHView;
class SHFrame;
class SHFramePeer;
class SHFeature;
class SHConcept;
class SHFeatureRegistry;
class SHTool;
class SHService;
class SHDocumentObject;
class SHFileType;
class SHPanel;

struct SHColor { unsigned char r = 0, g = 0, b = 0; };
struct SHRect { int x = 0, y = 0, width = 0, height = 0; };
struct SHPoint { int x = 0, y = 0; };
struct SHSize { int width = 0, height = 0; };

enum class SHRenderMode { Editing, Preview, Print, Export };
enum class SHDockPosition { Left, Right, Top, Bottom };
enum class SHControlType { Label, Button, TextField, CheckBox, Choice };

// ── Frame style ──────────────────────────────────────────────────────────────

/// Who draws the window frame.
enum class SHFrameDecoration {
    Native,     ///< The platform's title bar and borders.
    Borderless, ///< No native frame: the view covers the whole window and the
                ///< backend overlays a caption (menus, title, window buttons)
                ///< on its top edge.
};

/// Where a frame first appears.
enum class SHFramePlacement {
    Default,              ///< Wherever the platform puts it, at the frame's size.
    CenterOnActiveScreen, ///< Centered on the screen under the pointer.
};

/// How a frame looks and behaves as a window. Passed to the SHFrame
/// constructor; a backend applies what its platform supports and ignores
/// the rest.
struct SHFrameStyle {
    SHFrameDecoration decoration = SHFrameDecoration::Native;
    /// Borderless: radius of the top-left and top-right corners, in pixels.
    /// The bottom corners stay square. 0 for none.
    int topCornerRadius = 0;
    /// Borderless: height of the caption strip overlaid on the top of the
    /// view. The view should keep that much space free of its own controls.
    int captionHeight = 0;
    /// Borderless: show the frame's menus at the left of the caption.
    bool captionMenus = true;
    /// Borderless: show the frame's title centered in the caption.
    bool captionTitle = true;
    /// Borderless: drop a shadow under the window where the platform allows.
    bool shadow = true;
    /// Smallest size the user can resize the frame to; 0 for no limit.
    int minWidth = 0;
    int minHeight = 0;
    SHFramePlacement placement = SHFramePlacement::Default;
    /// With CenterOnActiveScreen: size the frame to this fraction of the
    /// screen's work area (0.8 = 80%); 0 keeps the frame's own size.
    double screenFraction = 0;
    /// Painted behind the view before SHView::OnDraw when hasBackground is set.
    bool hasBackground = false;
    SHColor background;

    /// A borderless window with rounded top corners and an overlaid caption.
    static SHFrameStyle Borderless(int topCornerRadius = 12, int captionHeight = 25) {
        SHFrameStyle style;
        style.decoration = SHFrameDecoration::Borderless;
        style.topCornerRadius = topCornerRadius;
        style.captionHeight = captionHeight;
        return style;
    }
};

// ── Input ────────────────────────────────────────────────────────────────────

enum class SHMouseButton { None, Left, Right, Middle };
enum class SHMouseEventType { Down, Up, Move, Wheel, Leave };

/// A pointer event in view coordinates.
struct SHMouseEvent {
    SHMouseEventType type = SHMouseEventType::Move;
    SHMouseButton button = SHMouseButton::None;
    int x = 0, y = 0;
    bool control = false; ///< Ctrl (Cmd on macOS).
    bool shift = false;
    bool alt = false;
    /// Wheel: rotation in notches * 120, positive away from the user.
    int wheelDelta = 0;
    /// Wheel: lines one notch should scroll (the system setting).
    int wheelLines = 3;
};

/// Keys with a meaning of their own; everything else is SHKey::Other and
/// identified by SHKeyEvent::nativeCode.
enum class SHKey {
    Other, Up, Down, Left, Right, Tab, Delete, Backspace, Enter, Escape,
    Home, End, PageUp, PageDown, Space,
};

struct SHKeyEvent {
    SHKey key = SHKey::Other;
    /// The platform's key code (a virtual-key code on Windows).
    int nativeCode = 0;
    bool control = false; ///< Ctrl (Cmd on macOS).
    bool shift = false;
    bool alt = false;
};

enum class SHCursor { Arrow, Hand, ResizeHorizontal, ResizeVertical, Text, Wait };

/// A platform event the backend does not translate itself (a timer, a
/// notification from a native child control, ...), passed through as is.
/// On Windows: window = HWND, message/wParam/lParam = the window message.
struct SHNativeEvent {
    void* window = nullptr;
    unsigned int message = 0;
    std::uintptr_t wParam = 0;
    std::intptr_t lParam = 0;
};

struct SHProperty {
    std::string name;
    std::string value;
};

struct SHControl {
    int id;
    SHControlType type;
    std::string label;
    std::string value;
};

}  // namespace shore
