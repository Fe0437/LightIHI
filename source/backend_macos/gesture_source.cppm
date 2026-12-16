/**
 * {file}
 * {brief} Declares the current platform's trackpad gesture source.
 *
 * AppKit events and windows stay private to the backend.
 */
export module lightihi.backend:gesture;

import std;

export import lightihi.gesture;

namespace lightihi::gesture
{
    /**
     * {brief} Private state of one gesture source, defined in the implementation unit.
     *
     * The name has module linkage: a consumer can hold the pointer but never complete the type.
     */
    class GestureSourceImplementation;
} // namespace lightihi::gesture

export namespace lightihi::gesture
{
    /** {brief} Why the current platform's gesture source could not be created. */
    enum class GestureSourceCreationError : std::uint8_t
    {
        OutOfMemory, ///< The source's state could not be allocated.
    };

    /**
     * {brief} Current-platform gesture source selected by LightIHI's build.
     *
     * On macOS it reports the trackpad's pinch, turn and two-finger double tap on the main thread, for
     * gestures that start over a window's content view. It leaves each event to the application too.
     */
    class GestureSource final : public IGestureSource
    {
      public:
        /** {brief} Create a stopped source. */
        [[nodiscard]] static std::expected<std::unique_ptr<GestureSource>, GestureSourceCreationError>
        Create() noexcept;

        ~GestureSource() override;

        GestureSource(const GestureSource &)            = delete;
        GestureSource(GestureSource &&)                 = delete;
        GestureSource &operator=(const GestureSource &) = delete;
        GestureSource &operator=(GestureSource &&)      = delete;

        /** {brief} Install capture on the calling application's main thread. */
        [[nodiscard]] std::expected<void, GestureSourceError> Start(IGestureReceiver &receiver) override;
        /** {brief} Remove capture on the main thread. */
        void Stop() noexcept override;

      private:
        struct ImplementationDeleter
        {
            void operator()(GestureSourceImplementation *implementation) const noexcept;
        };
        using Implementation = std::unique_ptr<GestureSourceImplementation, ImplementationDeleter>;

        explicit GestureSource(Implementation &&implementation) noexcept;

        Implementation _implementation;
    };
} // namespace lightihi::gesture
