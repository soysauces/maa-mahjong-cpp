#include "platform/platform.hpp"

#include <utility>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace platform {

bool CallbackFrameSource::capture(vision::GrayFrame& output, std::string& error) {
    if (!capture_) {
        error = "capture callback is not configured";
        return false;
    }
    return capture_(output, error);
}

bool CallbackInputSink::click(const Point point, std::string& error) {
    if (!click_) {
        error = "click callback is not configured";
        return false;
    }
    return click_(point, error);
}

#if defined(_WIN32)
bool WindowsFrameSource::capture(vision::GrayFrame& output, std::string& error) {
    const int width = GetSystemMetrics(SM_CXSCREEN);
    const int height = GetSystemMetrics(SM_CYSCREEN);
    if (width <= 0 || height <= 0) {
        error = "invalid primary screen dimensions";
        return false;
    }

    HDC screen = GetDC(nullptr);
    HDC memory = CreateCompatibleDC(screen);
    HBITMAP bitmap = CreateCompatibleBitmap(screen, width, height);
    if (!screen || !memory || !bitmap) {
        if (bitmap) DeleteObject(bitmap);
        if (memory) DeleteDC(memory);
        if (screen) ReleaseDC(nullptr, screen);
        error = "failed to create Windows capture surfaces";
        return false;
    }

    const HGDIOBJ previous = SelectObject(memory, bitmap);
    const bool copied = BitBlt(memory, 0, 0, width, height, screen, 0, 0, SRCCOPY | CAPTUREBLT) != 0;

    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(width) * height * 4);
    const int rows = copied ? GetDIBits(memory, bitmap, 0, static_cast<UINT>(height), rgba.data(), &info, DIB_RGB_COLORS) : 0;

    SelectObject(memory, previous);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);

    if (!copied || rows != height) {
        error = "Windows screen capture failed";
        return false;
    }
    for (std::size_t offset = 0; offset < rgba.size(); offset += 4) {
        std::swap(rgba[offset], rgba[offset + 2]);
        rgba[offset + 3] = 255;
    }
    const auto gray = vision::GrayFrame::from_rgba(static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height), rgba);
    if (!gray) {
        error = "failed to convert Windows frame to grayscale";
        return false;
    }
    output = *gray;
    return true;
}

bool WindowsInputSink::click(const Point point, std::string& error) {
    if (!SetCursorPos(static_cast<int>(point.x), static_cast<int>(point.y))) {
        error = "SetCursorPos failed";
        return false;
    }
    mouse_event(MOUSEEVENTF_LEFTDOWN, 0, 0, 0, 0);
    mouse_event(MOUSEEVENTF_LEFTUP, 0, 0, 0, 0);
    return true;
}
#endif
}
