/**
 * {file}
 * {brief} Adapts Swift AppKit gesture capture to the LightIHI gesture source contract.
 *
 * Framework objects and Swift ownership never cross the exported module API.
 */
module;

#include "../backend_apple/apple_gesture_sink.h"
#include "LightIHIMacOSCapture-Swift.h"

#include <gsl/pointers>

module lightihi.backend;

import std;

namespace lightihi::gesture
{
    namespace
    {
        using apple_detail::CapturedGesture;
        using apple_detail::CapturedGestureKind;
        using apple_detail::CapturedGesturePhase;

        static_assert(static_cast<std::uint8_t>(GesturePhase::Begin) ==
                      static_cast<std::uint8_t>(CapturedGesturePhase::Begin));
        static_assert(static_cast<std::uint8_t>(GesturePhase::Update) ==
                      static_cast<std::uint8_t>(CapturedGesturePhase::Update));
        static_assert(static_cast<std::uint8_t>(GesturePhase::End) ==
                      static_cast<std::uint8_t>(CapturedGesturePhase::End));
        static_assert(static_cast<std::uint8_t>(GesturePhase::Cancel) ==
                      static_cast<std::uint8_t>(CapturedGesturePhase::Cancel));

        [[nodiscard]] GestureVariant ToGesture(const CapturedGesture &captured) noexcept
        {
            const auto phase{static_cast<GesturePhase>(captured.Phase)};
            switch (captured.Kind)
            {
                case CapturedGestureKind::Pinch:
                    return Pinched{.Phase = phase, .Scale = captured.Amount};
                case CapturedGestureKind::Rotate:
                    return Rotated{.Phase = phase, .Radians = captured.Amount};
                case CapturedGestureKind::DoubleTap:
                    return DoubleTapped{};
            }
            return DoubleTapped{};
        }
    } // namespace

    class GestureSourceImplementation final : public apple_detail::IGestureTarget
    {
      public:
        // Sink borrows this object, which is pinned from here on.
        GestureSourceImplementation() noexcept : Sink{gsl::not_null<apple_detail::IGestureTarget *>{this}} {}

        ~GestureSourceImplementation() override
        {
            StopCapture();
        }

        GestureSourceImplementation(const GestureSourceImplementation &)            = delete;
        GestureSourceImplementation(GestureSourceImplementation &&)                 = delete;
        GestureSourceImplementation &operator=(const GestureSourceImplementation &) = delete;
        GestureSourceImplementation &operator=(GestureSourceImplementation &&)      = delete;

        // A value AppKit got wrong, such as a pinch to nothing, never reaches the receiver.
        void Submit(const CapturedGesture &captured) noexcept override
        {
            const GestureEvent event{
                .Gesture         = ToGesture(captured),
                .TimeNanoseconds = captured.TimeNanoseconds,
                .X               = captured.X,
                .Y               = captured.Y,
            };
            if (Receiver != nullptr && IsValid(event))
            {
                Receiver->Receive(event);
            }
        }

        [[nodiscard]] bool StartCapture() noexcept
        {
            StopCapture();
            Monitor = LightIHIMacOSCapture::createAppleGestureMonitor(&Sink);
            return Monitor != nullptr && LightIHIMacOSCapture::startAppleGestureMonitor(Monitor);
        }

        void StopCapture() noexcept
        {
            if (Monitor != nullptr)
            {
                LightIHIMacOSCapture::stopAppleGestureMonitor(Monitor);
                LightIHIMacOSCapture::destroyAppleGestureMonitor(Monitor);
                Monitor = nullptr;
            }
        }

        apple_detail::AppleGestureSink Sink;
        IGestureReceiver              *Receiver{};
        // Opaque Swift handle, typed void* by the generated header.
        void *Monitor{};
    };

    void GestureSource::ImplementationDeleter::operator()(GestureSourceImplementation *implementation) const noexcept
    {
        const std::unique_ptr<GestureSourceImplementation> owned{implementation};
    }

    GestureSource::GestureSource(Implementation &&implementation) noexcept : _implementation{std::move(implementation)}
    {
    }

    GestureSource::~GestureSource()
    {
        Stop();
    }

    std::expected<std::unique_ptr<GestureSource>, GestureSourceCreationError> GestureSource::Create() noexcept
    {
        Implementation implementation{new (std::nothrow) GestureSourceImplementation{}};
        if (!implementation)
        {
            return std::unexpected{GestureSourceCreationError::OutOfMemory};
        }
        auto source{std::unique_ptr<GestureSource>{new (std::nothrow) GestureSource{std::move(implementation)}}};
        if (!source)
        {
            return std::unexpected{GestureSourceCreationError::OutOfMemory};
        }
        return source;
    }

    std::expected<void, GestureSourceError> GestureSource::Start(IGestureReceiver &receiver)
    {
        auto &state{*_implementation};
        if (state.Receiver != nullptr)
        {
            return std::unexpected{GestureSourceError::AlreadyStarted};
        }
        state.Receiver = &receiver;
        if (!state.StartCapture())
        {
            state.StopCapture();
            state.Receiver = nullptr;
            return std::unexpected{GestureSourceError::Unavailable};
        }
        return {};
    }

    void GestureSource::Stop() noexcept
    {
        auto &state{*_implementation};
        state.StopCapture();
        state.Receiver = nullptr;
    }
} // namespace lightihi::gesture
