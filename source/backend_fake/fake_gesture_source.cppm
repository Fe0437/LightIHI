/**
 * {file}
 * {brief} Declares a gesture source that delivers only the gestures a test hands it.
 *
 * Operating-system capture is deliberately absent.
 */
export module lightihi.backend.fake:gesture;

import std;

export import lightihi.gesture;

export namespace lightihi::gesture::fake
{
    /** {brief} Why the fake gesture source did not deliver a gesture. */
    enum class FakeGestureError : std::uint8_t
    {
        NotStarted,     ///< No receiver is bound.
        InvalidGesture, ///< The gesture holds a value a real source never reports.
    };

    /**
     * {brief} Delivers scripted gestures synchronously, as a real source does on its thread.
     *
     * ```cpp
     * FakeGestureSource source{};
     * if (source.Start(receiver)) {
     *     source.Deliver({.Gesture = Pinched{.Phase = GesturePhase::Begin, .Scale = 1.1}});
     * }
     * ```
     */
    class FakeGestureSource final : public IGestureSource
    {
      public:
        FakeGestureSource()                                     = default;
        FakeGestureSource(const FakeGestureSource &)            = delete;
        FakeGestureSource(FakeGestureSource &&)                 = delete;
        FakeGestureSource &operator=(const FakeGestureSource &) = delete;
        FakeGestureSource &operator=(FakeGestureSource &&)      = delete;
        ~FakeGestureSource() override                           = default;

        /** {brief} Bind the receiver later deliveries go to. */
        [[nodiscard]] std::expected<void, GestureSourceError> Start(IGestureReceiver &receiver) override
        {
            if (_receiver != nullptr)
            {
                return std::unexpected{GestureSourceError::AlreadyStarted};
            }
            _receiver = &receiver;
            return {};
        }

        /** {brief} Let go of the receiver. */
        void Stop() noexcept override
        {
            _receiver = nullptr;
        }

        /** {brief} Hand `event` to the receiver now, if it is one a real source could report. */
        [[nodiscard]] std::expected<void, FakeGestureError> Deliver(const GestureEvent &event) const noexcept
        {
            if (_receiver == nullptr)
            {
                return std::unexpected{FakeGestureError::NotStarted};
            }
            if (!IsValid(event))
            {
                return std::unexpected{FakeGestureError::InvalidGesture};
            }
            _receiver->Receive(event);
            return {};
        }

      private:
        IGestureReceiver *_receiver{};
    };
} // namespace lightihi::gesture::fake
