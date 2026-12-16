/**
 * {file}
 * {brief} Proves which gestures are valid and that a gesture source delivers them as they were made.
 *
 * Operating-system capture stays in the backend contract test and the Swift mapping test.
 */

import std;

import lightihi.backend.fake;

using namespace lightihi::gesture;
using namespace lightihi::gesture::fake;

namespace
{
    /** {brief} Keeps every gesture it receives. */
    class RecordingReceiver final : public IGestureReceiver
    {
      public:
        std::vector<GestureEvent> Received;

        void Receive(const GestureEvent &event) noexcept override
        {
            Received.push_back(event);
        }
    };

    [[nodiscard]] bool RejectsWhatNoSourceReports()
    {
        constexpr double notANumber{std::numeric_limits<double>::quiet_NaN()};
        constexpr double infinity{std::numeric_limits<double>::infinity()};
        return IsValid({.Gesture = Pinched{.Phase = GesturePhase::Update, .Scale = 1.2}}) &&
               IsValid({.Gesture = Rotated{.Phase = GesturePhase::End, .Radians = -0.3}}) &&
               IsValid({.Gesture = DoubleTapped{}, .X = 4.0, .Y = 5.0}) &&
               !IsValid({.Gesture = Pinched{.Phase = GesturePhase::Update, .Scale = 0.0}}) &&
               !IsValid({.Gesture = Pinched{.Phase = GesturePhase::Update, .Scale = -1.0}}) &&
               !IsValid({.Gesture = Pinched{.Phase = GesturePhase::Update, .Scale = infinity}}) &&
               !IsValid({.Gesture = Rotated{.Phase = GesturePhase::Update, .Radians = notANumber}}) &&
               !IsValid({.Gesture = DoubleTapped{}, .X = notANumber});
    }

    [[nodiscard]] bool DeliversOnlyWhileStarted()
    {
        RecordingReceiver  receiver{};
        FakeGestureSource  source{};
        const GestureEvent turn{
            .Gesture         = Rotated{.Phase = GesturePhase::Begin, .Radians = 0.25},
            .TimeNanoseconds = 7U,
            .X               = 10.0,
            .Y               = 20.0,
        };
        const auto beforeStart{source.Deliver(turn)};
        const bool started{source.Start(receiver).has_value()};
        const auto twice{source.Start(receiver)};
        const bool delivered{source.Deliver(turn).has_value()};
        const auto invalid{source.Deliver({.Gesture = Pinched{.Phase = GesturePhase::Update, .Scale = 0.0}})};
        source.Stop();
        const auto afterStop{source.Deliver(turn)};

        const bool        receivedOne{receiver.Received.size() == 1U};
        const auto *const received{receivedOne ? std::get_if<Rotated>(&receiver.Received.front().Gesture) : nullptr};
        return !beforeStart && beforeStart.error() == FakeGestureError::NotStarted && started && !twice &&
               twice.error() == GestureSourceError::AlreadyStarted && delivered && !invalid &&
               invalid.error() == FakeGestureError::InvalidGesture && !afterStop && received != nullptr &&
               received->Phase == GesturePhase::Begin && received->Radians == 0.25 &&
               receiver.Received.front().TimeNanoseconds == 7U && receiver.Received.front().X == 10.0 &&
               receiver.Received.front().Y == 20.0;
    }
} // namespace

int main()
{
    return RejectsWhatNoSourceReports() && DeliversOnlyWhileStarted() &&
                   !GestureSourceErrorMessage(GestureSourceError::Unavailable).empty()
               ? 0
               : 1;
}
