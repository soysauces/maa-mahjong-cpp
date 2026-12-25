#pragma once

#include "vision/vision.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <utility>

namespace platform {

enum class Kind { Windows, AndroidEmulator, Web };
struct Point { std::uint32_t x{}; std::uint32_t y{}; };
struct Click { Point point; };

class FrameSource {
public:
    virtual ~FrameSource() = default;
    [[nodiscard]] virtual Kind kind() const noexcept = 0;
    virtual bool capture(vision::GrayFrame& output, std::string& error) = 0;
};

class InputSink {
public:
    virtual ~InputSink() = default;
    [[nodiscard]] virtual Kind kind() const noexcept = 0;
    virtual bool click(Point point, std::string& error) = 0;
};

using CaptureCallback = std::function<bool(vision::GrayFrame&, std::string&)>;
using ClickCallback = std::function<bool(Point, std::string&)>;

class CallbackFrameSource final : public FrameSource {
public:
    CallbackFrameSource(Kind kind, CaptureCallback capture)
        : kind_(kind), capture_(std::move(capture)) {}

    [[nodiscard]] Kind kind() const noexcept override { return kind_; }
    bool capture(vision::GrayFrame& output, std::string& error) override;

private:
    Kind kind_;
    CaptureCallback capture_;
};

class CallbackInputSink final : public InputSink {
public:
    CallbackInputSink(Kind kind, ClickCallback click)
        : kind_(kind), click_(std::move(click)) {}

    [[nodiscard]] Kind kind() const noexcept override { return kind_; }
    bool click(Point point, std::string& error) override;

private:
    Kind kind_;
    ClickCallback click_;
};

#if defined(_WIN32)
class WindowsFrameSource final : public FrameSource {
public:
    [[nodiscard]] Kind kind() const noexcept override { return Kind::Windows; }
    bool capture(vision::GrayFrame& output, std::string& error) override;
};

class WindowsInputSink final : public InputSink {
public:
    [[nodiscard]] Kind kind() const noexcept override { return Kind::Windows; }
    bool click(Point point, std::string& error) override;
};
#endif

} // namespace platform
