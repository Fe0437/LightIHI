/**
 * {file}
 * {brief} Defines the private value boundary between Swift gesture capture and C++ delivery.
 *
 * AppKit and UIKit objects never cross this boundary, and nothing here queues: a gesture is
 * delivered while the platform waits.
 */
#pragma once

#include <cstdint>
#include <gsl/pointers>

namespace lightihi::gesture::apple_detail
{
    /** {brief} Which gesture an Apple adapter captured. */
    enum class CapturedGestureKind : std::uint8_t
    {
        Pinch,     ///< Two fingers moved apart or together; the amount is a scale.
        Rotate,    ///< Two fingers turned; the amount is in radians, clockwise on the screen.
        DoubleTap, ///< Two fingers tapped twice; no amount.
    };

    /** {brief} Where a continuing gesture is in its life, in the order of the exported phase. */
    enum class CapturedGesturePhase : std::uint8_t
    {
        Begin,  ///< The fingers started the gesture.
        Update, ///< The gesture went on.
        End,    ///< The fingers lifted.
        Cancel, ///< The system took the gesture back.
    };

    /** {brief} One captured Apple gesture expressed without framework objects. */
    struct CapturedGesture
    {
        CapturedGestureKind  Kind{};            ///< What the fingers did.
        CapturedGesturePhase Phase{};           ///< Where a pinch or turn is in its life.
        double               Amount{};          ///< Scale for a pinch, radians for a turn.
        std::uint64_t        TimeNanoseconds{}; ///< Monotonic event time.
        double               X{};               ///< Window points from the left.
        double               Y{};               ///< Window points from the top.
    };

    /** {brief} Consumes framework-free captured gestures on the capture thread. */
    class IGestureTarget
    {
      public:
        IGestureTarget()                                  = default;
        IGestureTarget(const IGestureTarget &)            = delete;
        IGestureTarget(IGestureTarget &&)                 = delete;
        IGestureTarget &operator=(const IGestureTarget &) = delete;
        IGestureTarget &operator=(IGestureTarget &&)      = delete;
        virtual ~IGestureTarget()                         = default;

        /** {brief} Translate and deliver one captured gesture. */
        virtual void Submit(const CapturedGesture &gesture) noexcept = 0;
    };

    /**
     * {brief} Receives framework-free gestures from a platform capture adapter.
     *
     * Swift holds this by raw pointer and calls its non-virtual method directly, so the type stays
     * concrete and non-polymorphic. The dispatch to IGestureTarget happens entirely inside C++.
     */
    class AppleGestureSink
    {
      public:
        explicit constexpr AppleGestureSink(gsl::not_null<IGestureTarget *> target) noexcept : _target{target} {}

        /** {brief} Deliver one gesture already translated by an Apple adapter. */
        void Submit(const CapturedGesture &gesture) const noexcept
        {
            _target->Submit(gesture);
        }

      private:
        gsl::not_null<IGestureTarget *> _target;
    };
} // namespace lightihi::gesture::apple_detail
