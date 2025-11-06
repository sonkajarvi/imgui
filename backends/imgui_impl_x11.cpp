// dear imgui: Platform Backend for X11
// This needs to be used along with a Renderer (e.g. OpenGL3, Vulkan..)

// Implemented features:
//  [ ] Platform: Clipboard support
//  [X] Platform: Mouse support.
//  [X] Platform: Keyboard support.
//  [ ] Platform: Gamepad support.
//  [ ] Platform: Mouse cursor shape and visibility (ImGuiBackendFlags_HasMouseCursors). Disable with 'io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange'.

// You can use unmodified imgui_impl_* files in your project. See examples/ folder for examples of using this.
// Prefer including the entire imgui/ repository into your project (either as a copy or as a submodule), and only build the backends you need.
// Learn about Dear ImGui:
// - FAQ                  https://dearimgui.com/faq
// - Getting Started      https://dearimgui.com/getting-started
// - Documentation        https://dearimgui.com/docs (same as your local docs/ folder).
// - Introduction, links and more at the top of imgui.cpp

// CHANGELOG
// (minor and older changes stripped away, please see git history for details)
//  2025-11-06: Initial implementation. Added basic mouse and keyboard support.

#include "imgui.h"
#ifndef IMGUI_DISABLE
#include "imgui_impl_x11.h"

#include <stdint.h>
#include <time.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/XKBlib.h>

struct ImGui_ImplX11_Data
{
    Display                    *_Display;
    Window                      _Window;
    XIM                         _XIM;
    XIC                         _XIC;
    int64_t                     LastTime;
    ImGuiMouseCursor            LastMouseCursor;
};

static bool ImGui_ImplX11_GetTime(int64_t *time)
{
    struct timespec ts;

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
        return false;

    *time = ts.tv_sec * 1000000000 + ts.tv_nsec;
    return true;
}

static ImGui_ImplX11_Data* ImGui_ImplX11_GetBackendData()
{
    return ImGui::GetCurrentContext() ? (ImGui_ImplX11_Data*)ImGui::GetIO().BackendPlatformUserData : nullptr;
}

static ImGui_ImplX11_Data* ImGui_ImplX11_GetBackendData(ImGuiIO& io)
{
    return (ImGui_ImplX11_Data*)io.BackendPlatformUserData;
}

static void ImGui_ImplX11_UpdateMouseData(ImGuiIO& io)
{
    ImGui_ImplX11_Data* bd = ImGui_ImplX11_GetBackendData(io);

    // TODO: Check if the app is focused
    const bool is_app_focused = true;
    if (is_app_focused)
    {
        // TODO: (Optional) Set OS mouse position from Dear ImGui if requested (rarely used, only when io.ConfigNavMoveSetMousePos is enabled by user)

        int x, y, tmp;
        XQueryPointer(bd->_Display, bd->_Window, (Window*)&tmp, (Window*)&tmp, &tmp, &tmp, &x, &y, (unsigned int*)&tmp);
        io.AddMousePosEvent((float)x, (float)y);
    }
}

IMGUI_IMPL_API bool ImGui_ImplX11_Init(void *display, unsigned long window)
{
    ImGuiIO& io = ImGui::GetIO();
    IMGUI_CHECKVERSION();
    IM_ASSERT(io.BackendPlatformUserData == nullptr && "Already initialized a platform backend!");

    time_t time;
    if (!ImGui_ImplX11_GetTime(&time))
        return false;

    // TODO: Setup backend capabilities flags
    ImGui_ImplX11_Data* bd = IM_NEW(ImGui_ImplX11_Data)();
    io.BackendPlatformUserData = (void*)bd;
    io.BackendPlatformName = "imgui_impl_x11";

    bd->_Display = (Display *)display;
    bd->_Window = window;
    bd->LastTime = time;
    bd->LastMouseCursor = ImGuiMouseCursor_COUNT;

    XSetLocaleModifiers("");
    bd->_XIM = XOpenIM(bd->_Display, nullptr, nullptr, nullptr);
    if (bd->_XIM == nullptr)
    {
        XSetLocaleModifiers("@im=none");
        bd->_XIM = XOpenIM(bd->_Display, nullptr, nullptr, nullptr);
    }

    bd->_XIC = XCreateIC(bd->_XIM, XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
        XNClientWindow, bd->_Window, XNFocusWindow, bd->_Window, nullptr);
    XSetICFocus(bd->_XIC);

    return true;
}

void ImGui_ImplX11_Shutdown()
{
    ImGui_ImplX11_Data* bd = ImGui_ImplX11_GetBackendData();
    IM_ASSERT(bd != nullptr && "No platform backend to shutdown, or already shutdown?");
    ImGuiIO& io = ImGui::GetIO();
    ImGuiPlatformIO& platform_io = ImGui::GetPlatformIO();

    io.BackendPlatformName = nullptr;
    io.BackendPlatformUserData = nullptr;
    platform_io.ClearPlatformHandlers();
    IM_DELETE(bd);
}

void ImGui_ImplX11_NewFrame()
{
    ImGui_ImplX11_Data* bd = ImGui_ImplX11_GetBackendData();
    IM_ASSERT(bd != nullptr && "Context or backend not initialized? Did you call ImGui_ImplX11_InitForOpenGL()?");
    ImGuiIO& io = ImGui::GetIO();

    // Setup display size (every frame to accommodate for window resizing)
    XWindowAttributes wa;
    XGetWindowAttributes(bd->_Display, bd->_Window, &wa);
    io.DisplaySize = ImVec2((float)wa.width, (float)wa.height);

    // Setup time step
    int64_t current_time = 0;
    ImGui_ImplX11_GetTime(&current_time);
    io.DeltaTime = (float)(current_time - bd->LastTime) / 1000000000.0f;
    bd->LastTime = current_time;

    // Update OS mouse position
    ImGui_ImplX11_UpdateMouseData(io);

    // TODO: Update OS mouse cursor with the cursor requested by imgui
    // TODO: Update game controllers (if enabled and available)
}

static ImGuiKey ImGui_ImplX11_KeySymToImGuiKey(KeySym keysym)
{
    switch (keysym)
    {
    case XK_Tab: return ImGuiKey_Tab;
    case XK_Left: return ImGuiKey_LeftArrow;
    case XK_Right: return ImGuiKey_RightArrow;
    case XK_Up: return ImGuiKey_UpArrow;
    case XK_Down: return ImGuiKey_DownArrow;
    case XK_Page_Up: return ImGuiKey_PageUp;
    case XK_Page_Down: return ImGuiKey_PageDown;
    case XK_Home: return ImGuiKey_Home;
    case XK_End: return ImGuiKey_End;
    case XK_Insert: return ImGuiKey_Insert;
    case XK_Delete: return ImGuiKey_Delete;
    case XK_BackSpace: return ImGuiKey_Backspace;
    case XK_space: return ImGuiKey_Space;
    case XK_Return: return ImGuiKey_Enter;
    case XK_Escape: return ImGuiKey_Escape;
    case XK_apostrophe: return ImGuiKey_Apostrophe;
    case XK_comma: return ImGuiKey_Comma;
    case XK_minus: return ImGuiKey_Minus;
    case XK_period: return ImGuiKey_Period;
    case XK_slash: return ImGuiKey_Slash;
    case XK_semicolon: return ImGuiKey_Semicolon;
    case XK_equal: return ImGuiKey_Equal;
    case XK_bracketleft: return ImGuiKey_LeftBracket;
    case XK_backslash: return ImGuiKey_Backslash;
    case XK_bracketright: return ImGuiKey_RightBracket;
    case XK_grave: return ImGuiKey_GraveAccent;
    case XK_Caps_Lock: return ImGuiKey_CapsLock;
    case XK_Scroll_Lock: return ImGuiKey_ScrollLock;
    case XK_Num_Lock: return ImGuiKey_NumLock;
    case XK_Print: return ImGuiKey_PrintScreen;
    case XK_Pause: return ImGuiKey_Pause;
    case XK_KP_0: return ImGuiKey_Keypad0;
    case XK_KP_1: return ImGuiKey_Keypad1;
    case XK_KP_2: return ImGuiKey_Keypad2;
    case XK_KP_3: return ImGuiKey_Keypad3;
    case XK_KP_4: return ImGuiKey_Keypad4;
    case XK_KP_5: return ImGuiKey_Keypad5;
    case XK_KP_6: return ImGuiKey_Keypad6;
    case XK_KP_7: return ImGuiKey_Keypad7;
    case XK_KP_8: return ImGuiKey_Keypad8;
    case XK_KP_9: return ImGuiKey_Keypad9;
    case XK_KP_Separator: return ImGuiKey_KeypadDecimal;
    case XK_KP_Divide: return ImGuiKey_KeypadDivide;
    case XK_KP_Multiply: return ImGuiKey_KeypadMultiply;
    case XK_KP_Subtract: return ImGuiKey_KeypadSubtract;
    case XK_KP_Add: return ImGuiKey_KeypadAdd;
    case XK_KP_Enter: return ImGuiKey_KeypadEnter;
    case XK_Shift_L: return ImGuiKey_LeftShift;
    case XK_Control_L: return ImGuiKey_LeftCtrl;
    case XK_Alt_L: return ImGuiKey_LeftAlt;
    case XK_Super_L: return ImGuiKey_LeftSuper;
    case XK_Shift_R: return ImGuiKey_RightShift;
    case XK_Control_R: return ImGuiKey_RightCtrl;
    case XK_Alt_R: return ImGuiKey_RightAlt;
    case XK_Super_R: return ImGuiKey_RightSuper;
    case XK_Menu: return ImGuiKey_Menu;
    case XK_0: return ImGuiKey_0;
    case XK_1: return ImGuiKey_1;
    case XK_2: return ImGuiKey_2;
    case XK_3: return ImGuiKey_3;
    case XK_4: return ImGuiKey_4;
    case XK_5: return ImGuiKey_5;
    case XK_6: return ImGuiKey_6;
    case XK_7: return ImGuiKey_7;
    case XK_8: return ImGuiKey_8;
    case XK_9: return ImGuiKey_9;
    case XK_a: return ImGuiKey_A;
    case XK_b: return ImGuiKey_B;
    case XK_c: return ImGuiKey_C;
    case XK_d: return ImGuiKey_D;
    case XK_e: return ImGuiKey_E;
    case XK_f: return ImGuiKey_F;
    case XK_g: return ImGuiKey_G;
    case XK_h: return ImGuiKey_H;
    case XK_i: return ImGuiKey_I;
    case XK_j: return ImGuiKey_J;
    case XK_k: return ImGuiKey_K;
    case XK_l: return ImGuiKey_L;
    case XK_m: return ImGuiKey_M;
    case XK_n: return ImGuiKey_N;
    case XK_o: return ImGuiKey_O;
    case XK_p: return ImGuiKey_P;
    case XK_q: return ImGuiKey_Q;
    case XK_r: return ImGuiKey_R;
    case XK_s: return ImGuiKey_S;
    case XK_t: return ImGuiKey_T;
    case XK_u: return ImGuiKey_U;
    case XK_v: return ImGuiKey_V;
    case XK_w: return ImGuiKey_W;
    case XK_x: return ImGuiKey_X;
    case XK_y: return ImGuiKey_Y;
    case XK_z: return ImGuiKey_Z;
    case XK_F1: return ImGuiKey_F1;
    case XK_F2: return ImGuiKey_F2;
    case XK_F3: return ImGuiKey_F3;
    case XK_F4: return ImGuiKey_F4;
    case XK_F5: return ImGuiKey_F5;
    case XK_F6: return ImGuiKey_F6;
    case XK_F7: return ImGuiKey_F7;
    case XK_F8: return ImGuiKey_F8;
    case XK_F9: return ImGuiKey_F9;
    case XK_F10: return ImGuiKey_F10;
    case XK_F11: return ImGuiKey_F11;
    case XK_F12: return ImGuiKey_F12;
    case XK_F13: return ImGuiKey_F13;
    case XK_F14: return ImGuiKey_F14;
    case XK_F15: return ImGuiKey_F15;
    case XK_F16: return ImGuiKey_F16;
    case XK_F17: return ImGuiKey_F17;
    case XK_F18: return ImGuiKey_F18;
    case XK_F19: return ImGuiKey_F19;
    case XK_F20: return ImGuiKey_F20;
    case XK_F21: return ImGuiKey_F21;
    case XK_F22: return ImGuiKey_F22;
    case XK_F23: return ImGuiKey_F23;
    case XK_F24: return ImGuiKey_F24;
    default: break;
    }

    return ImGuiKey_None;
}

extern IMGUI_IMPL_API void ImGui_ImplX11_ProcessEvent(XEvent *event);
extern IMGUI_IMPL_API void ImGui_ImplX11_ProcessEventEx(XEvent *event, ImGuiIO& io);

IMGUI_IMPL_API void ImGui_ImplX11_ProcessEvent(XEvent *event)
{
    if (ImGui::GetCurrentContext() == nullptr)
        return;
    return ImGui_ImplX11_ProcessEventEx(event, ImGui::GetIO());
}

IMGUI_IMPL_API void ImGui_ImplX11_ProcessEventEx(XEvent *event, ImGuiIO& io)
{
    ImGui_ImplX11_Data* bd = ImGui_ImplX11_GetBackendData();
    if (bd == nullptr)
        return;

    switch (event->type)
    {
    case ButtonPress:
    case ButtonRelease:
    {
        int button = event->xbutton.button;

        if (button == Button4 || button == Button5)
        {
            io.AddMouseWheelEvent(0.0f, button == Button4 ? 1.0f : -1.0f);
        }
        else
        {
            // Remap mouse buttons
            switch (button)
            {
            case Button1: button = 0; break;
            case Button2: button = 2; break;
            case Button3: button = 1; break;
            case 8:       button = 3; break;
            case 9:       button = 4; break;
            default:      return;
            }

            const bool is_button_down = (event->type == ButtonPress);
            io.AddMouseButtonEvent(button, is_button_down);
        }

        return;
    }
    case KeyPress:
    case KeyRelease:
    {
        const bool is_key_down = (event->type == KeyPress);
        const KeySym keysym = XkbKeycodeToKeysym(bd->_Display, event->xkey.keycode, 0, 0);

        // Submit modifiers
        switch (keysym)
        {
        case XK_Shift_L:
        case XK_Shift_R:
            io.AddKeyEvent(ImGuiMod_Shift, is_key_down);
            break;
        case XK_Control_L:
        case XK_Control_R:
            io.AddKeyEvent(ImGuiMod_Ctrl, is_key_down);
            break;
        case XK_Meta_L:
        case XK_Meta_R:
        case XK_Alt_L:
        case XK_Alt_R:
            io.AddKeyEvent(ImGuiMod_Alt, is_key_down);
            break;
        case XK_Super_L:
        case XK_Super_R:
            io.AddKeyEvent(ImGuiMod_Super, is_key_down);
            break;
        case XK_Hyper_L:
        case XK_Hyper_R:
            io.AddKeyEvent(ImGuiMod_Shift, is_key_down);
            io.AddKeyEvent(ImGuiMod_Ctrl, is_key_down);
            io.AddKeyEvent(ImGuiMod_Alt, is_key_down);
            io.AddKeyEvent(ImGuiMod_Super, is_key_down);
            break;
        }

        const ImGuiKey key = ImGui_ImplX11_KeySymToImGuiKey(keysym);
        if (key != ImGuiKey_None)
            io.AddKeyEvent(key, is_key_down);

        if (is_key_down)
        {
            char buffer[16];
            Status status;

            int length = Xutf8LookupString(bd->_XIC, &event->xkey, buffer, sizeof(buffer) - 1, nullptr, &status);
            if (status != XBufferOverflow)
            {
                buffer[length] = '\0';
                io.AddInputCharactersUTF8(buffer);
            }
        }

        return;
    }
    }
}

#endif // #ifndef IMGUI_DISABLE
