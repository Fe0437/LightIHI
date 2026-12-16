/**
 * {file}
 * {brief} Defines the gestures a person makes with two fingers on a trackpad or a touch surface, and how a source
 * delivers them.
 *
 * Operating-system capture, what a gesture should do in an application, and pen input stay outside this module.
 */
export module lightihi.gesture;

import std;

export namespace lightihi::gesture
{
    /** {brief} Where a continuing gesture is in its life. */
    enum class GesturePhase : std::uint8_t
    {
        Begin,  ///< The fingers started the gesture; the amount may already be non-zero.
        Update, ///< The gesture went on.
        End,    ///< The fingers lifted; the amount may still be non-zero.
        Cancel, ///< The system took the gesture back, such as when another application claimed it.
    };

    /** {brief} Two fingers moved apart or together. */
    struct Pinched
    {
        GesturePhase Phase{};    ///< Where the pinch is in its life.
        double       Scale{1.0}; ///< How much larger the fingers' spread is than at the last report; positive.
    };

    /** {brief} Two fingers turned around each other. */
    struct Rotated
    {
        GesturePhase Phase{};   ///< Where the turn is in its life.
        double       Radians{}; ///< How far they turned since the last report, clockwise on the screen.
    };

    /** {brief} Two fingers tapped twice, such as to fit what is shown to the screen. */
    struct DoubleTapped
    {
    };

    /** {brief} One kind of gesture and what it measured. */
    using GestureVariant = std::variant<Pinched, Rotated, DoubleTapped>;

    /** {brief} One gesture, where and when it happened. */
    struct GestureEvent
    {
        GestureVariant Gesture{};         ///< What the fingers did.
        std::uint64_t  TimeNanoseconds{}; ///< Monotonic event time.
        double         X{};               ///< Where the pointer was, in window points from the left.
        double         Y{};               ///< Where the pointer was, in window points from the top.
    };

    /** {brief} Whether `event` holds only finite values, and a pinch only a positive scale. */
    [[nodiscard]] inline bool IsValid(const GestureEvent &event) noexcept
    {
        const bool isPlaced{std::isfinite(event.X) && std::isfinite(event.Y)};
        if (const auto *const pinch{std::get_if<Pinched>(&event.Gesture)})
        {
            return isPlaced && std::isfinite(pinch->Scale) && pinch->Scale > 0.0;
        }
        if (const auto *const turn{std::get_if<Rotated>(&event.Gesture)})
        {
            return isPlaced && std::isfinite(turn->Radians);
        }
        return isPlaced;
    }

    /** {brief} Why a gesture source could not start. */
    enum class GestureSourceError : std::uint8_t
    {
        AlreadyStarted, ///< A receiver is already bound.
        Unavailable,    ///< The platform cannot report gestures here, such as with no application running.
    };

    /** {brief} Human-readable explanation for one gesture source error. */
    [[nodiscard]] constexpr std::string_view GestureSourceErrorMessage(const GestureSourceError error) noexcept
    {
        switch (error)
        {
            case GestureSourceError::AlreadyStarted:
                return "the gesture source is already started";
            case GestureSourceError::Unavailable:
                return "the platform cannot report gestures here";
        }
        return "the gesture source failed for an unknown reason";
    }

    /** {brief} Receives gestures synchronously, on the thread the source reports them on. */
    class IGestureReceiver
    {
      public:
        IGestureReceiver()                                    = default;
        IGestureReceiver(const IGestureReceiver &)            = delete;
        IGestureReceiver(IGestureReceiver &&)                 = delete;
        IGestureReceiver &operator=(const IGestureReceiver &) = delete;
        IGestureReceiver &operator=(IGestureReceiver &&)      = delete;
        virtual ~IGestureReceiver()                           = default;

        /** {brief} Take note of one gesture; quick and never blocking, because the platform waits for it. */
        virtual void Receive(const GestureEvent &event) noexcept = 0;
    };

    /**
     * {brief} Reports the gestures of one platform.
     *
     * ```cpp
     * auto source{GestureSource::Create()};       // from lightihi.backend
     * if (source && (*source)->Start(receiver)) { // receiver.Receive gets each gesture
     * }
     * ```
     */
    class IGestureSource
    {
      public:
        IGestureSource()                                  = default;
        IGestureSource(const IGestureSource &)            = delete;
        IGestureSource(IGestureSource &&)                 = delete;
        IGestureSource &operator=(const IGestureSource &) = delete;
        IGestureSource &operator=(IGestureSource &&)      = delete;
        virtual ~IGestureSource()                         = default;

        /** {brief} Report every later gesture to `receiver`, which outlives the source or its Stop. */
        [[nodiscard]] virtual std::expected<void, GestureSourceError> Start(IGestureReceiver &receiver) = 0;
        /** {brief} Report nothing more, and let go of the receiver. */
        virtual void Stop() noexcept = 0;
    };
} // namespace lightihi::gesture
