/**
 * {file}
 * {brief} Proves the automatically selected backend exposes the portable C++23 API.
 *
 * Backend implementation details and physical input stay outside this test.
 */

import std;

import lightihi.backend;

using namespace lightihi::pen;

static_assert(std::derived_from<InputSource, IInputSource>);
static_assert(std::same_as<decltype(InputSource::Create()),
                           std::expected<std::unique_ptr<InputSource>, InputSourceCreationError>>);
static_assert(
    std::same_as<decltype(std::declval<const IInputSource &>().SupportsCapabilities(InputCapability::None)), bool>);
static_assert(std::derived_from<lightihi::gesture::GestureSource, lightihi::gesture::IGestureSource>);

namespace
{
    /** {brief} Takes gestures and keeps none. */
    class IgnoringGestureReceiver final : public lightihi::gesture::IGestureReceiver
    {
      public:
        void Receive(const lightihi::gesture::GestureEvent & /*event*/) noexcept override {}
    };

    /** {brief} With no application running there is nothing to capture, and a refused start binds nothing. */
    [[nodiscard]] bool GesturesNeedAnApplication()
    {
        using lightihi::gesture::GestureSourceError;
        auto source{lightihi::gesture::GestureSource::Create()};
        if (!source)
        {
            return false;
        }
        IgnoringGestureReceiver receiver{};
        const auto              first{(*source)->Start(receiver)};
        const auto              second{(*source)->Start(receiver)};
        return !first && first.error() == GestureSourceError::Unavailable && !second &&
               second.error() == GestureSourceError::Unavailable;
    }
} // namespace

int main()
{
    const auto invalid{InputSource::Create({.MaximumQueuedBatches = 0U})};
    const auto source{InputSource::Create({.MaximumQueuedBatches = 2U})};
    if (invalid || invalid.error() != InputSourceCreationError::InvalidDescriptor ||
        InputSourceCreationErrorMessage(invalid.error()).empty() || !source || !GesturesNeedAnApplication())
    {
        return 1;
    }

    const auto capabilities{(*source)->Capabilities()};
    const auto requested{InputCapability::Pressure | InputCapability::Tilt | InputCapability::Eraser};
    if ((*source)->SupportsCapabilities(requested) != Supports(capabilities, requested))
    {
        return 1;
    }
    const auto available{static_cast<std::uint16_t>(capabilities.Available)};
    const auto known{static_cast<std::uint16_t>(AllInputCapabilities)};
    return (available & static_cast<std::uint16_t>(~known)) == 0U && capabilities.MaximumBatchSamples > 0U &&
                   capabilities.MaximumBatchSamples <= MaximumBatchSamples
               ? 0
               : 1;
}
