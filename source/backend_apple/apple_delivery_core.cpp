/**
 * {file}
 * {brief} Implements bounded framework-free Apple event delivery.
 *
 * No AppKit, UIKit, receiver, or public module type is used here.
 */
#include "apple_delivery_core.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <numbers>

namespace lightphi::input::apple_detail
{
    namespace
    {
        constexpr double HalfPi{std::numbers::pi_v<double> / 2.0};

        [[nodiscard]] constexpr std::uint16_t Bit(CapturedCapability capability) noexcept
        {
            return static_cast<std::uint16_t>(capability);
        }
    } // namespace

    AppleDeliveryCore::AppleDeliveryCore(const std::uint32_t                    queueCapacity,
                                         const gsl::not_null<IDeliveryTarget *> target) noexcept
        : _queue{new (std::nothrow) Delivery[queueCapacity]{}}, _target{target}, _capacity{queueCapacity},
          _capabilities{Bit(CapturedCapability::Timestamp)}
    {
    }

    AppleDeliveryCore::~AppleDeliveryCore() = default;

    bool AppleDeliveryCore::IsValid() const noexcept
    {
        // The delivery target is gsl::not_null, so only the fixed queue allocation can fail here.
        return _queue != nullptr && _capacity != 0U;
    }

    void AppleDeliveryCore::Start() noexcept
    {
        _head    = 0U;
        _size    = 0U;
        _started = true;
        _resetContact();
    }

    void AppleDeliveryCore::Stop() noexcept
    {
        if (_started && _contactOpen)
        {
            _head = 0U;
            _size = 0U;
            const Delivery cancellation{
                .Slot         = 0U,
                .Contact      = _contact,
                .BatchOrdinal = _batchOrdinal + 1U,
                .Phase        = DeliveryPhase::Cancel,
            };
            _deliveries().front() = cancellation;
            _size     = 1U;
            _drain();
        }
        _head    = 0U;
        _size    = 0U;
        _started = false;
        _resetContact();
    }

    bool AppleDeliveryCore::Submit(const CapturedEvent &event) noexcept
    {
        _submit(event);
        return HasPending();
    }

    bool AppleDeliveryCore::RetryPending() noexcept
    {
        _drain();
        return HasPending();
    }

    bool AppleDeliveryCore::HasPending() const noexcept
    {
        return _started && _size != 0U;
    }

    void AppleDeliveryCore::_submit(const CapturedEvent &event) noexcept
    {
        if (!_started)
        {
            return;
        }
        if (event.Kind == CapturedEventKind::DeviceObserved)
        {
            _capabilities = event.Capabilities | Bit(CapturedCapability::Timestamp);
            return;
        }
        if (event.Kind == CapturedEventKind::Hover || event.Kind == CapturedEventKind::Leave)
        {
            _submitAboveTheSurface(event);
            return;
        }
        if (event.Kind == CapturedEventKind::Cancel)
        {
            if (_contactOpen)
            {
                if (!_enqueue({.Contact = _contact, .BatchOrdinal = ++_batchOrdinal, .Phase = DeliveryPhase::Cancel}))
                {
                    return;
                }
                _resetContact();
                _drain();
            }
            return;
        }
        if (event.Kind == CapturedEventKind::Begin && _contactOpen)
        {
            if (!_enqueue({.Contact = _contact, .BatchOrdinal = ++_batchOrdinal, .Phase = DeliveryPhase::Cancel}))
            {
                return;
            }
            _resetContact();
        }
        if (event.Kind == CapturedEventKind::Begin)
        {
            // A contact ends the hover: the receiver learns it from the contact itself.
            _hovering     = false;
            _contactOpen  = true;
            _contact      = ++_nextContact;
            _batchOrdinal = 0U;
            _sequence     = 0U;
        }
        else if (!_contactOpen)
        {
            return;
        }

        _learnCapabilities(event);

        DeliveryPhase phase{DeliveryPhase::Update};
        if (event.Kind == CapturedEventKind::Begin)
        {
            phase = DeliveryPhase::Begin;
        }
        else if (event.Kind == CapturedEventKind::End)
        {
            phase = DeliveryPhase::End;
        }
        if (!_enqueue({
                .Contact         = _contact,
                .BatchOrdinal    = ++_batchOrdinal,
                .Sample          = ++_nextSample,
                .Sequence        = ++_sequence,
                .TimeNanoseconds = event.TimeNanoseconds,
                .X               = event.X,
                .Y               = event.Y,
                .Pressure        = std::clamp(event.Pressure, 0.0, 1.0),
                .TiltXRadians    = std::clamp(event.TiltXRadians, -HalfPi, HalfPi),
                .TiltYRadians    = std::clamp(event.TiltYRadians, -HalfPi, HalfPi),
                .TwistRadians    = event.TwistRadians,
                .Phase           = phase,
                .Eraser          = event.Eraser,
            }))
        {
            return;
        }
        if (event.Kind == CapturedEventKind::End)
        {
            _resetContact();
        }
        _drain();
    }

    void AppleDeliveryCore::_submitAboveTheSurface(const CapturedEvent &event) noexcept
    {
        // Nothing above the surface while a contact is open, or from a device that cannot hover.
        if (_contactOpen || (_capabilities & Bit(CapturedCapability::Hover)) == 0U)
        {
            return;
        }
        if (event.Kind == CapturedEventKind::Leave)
        {
            // A hover or a leave is optional: one that finds the queue full is dropped rather than stopping
            // the source. A lost leave does no harm, because the next contact clears what the hover showed.
            if (!_hovering || _size == _capacity || !_enqueue({.Phase = DeliveryPhase::Leave}))
            {
                return;
            }
            _hovering = false;
            _drain();
            return;
        }
        _learnCapabilities(event);
        const Delivery hover{
            .Sample          = ++_nextSample,
            .TimeNanoseconds = event.TimeNanoseconds,
            .X               = event.X,
            .Y               = event.Y,
            .Pressure        = 0.0,
            .TiltXRadians    = std::clamp(event.TiltXRadians, -HalfPi, HalfPi),
            .TiltYRadians    = std::clamp(event.TiltYRadians, -HalfPi, HalfPi),
            .TwistRadians    = event.TwistRadians,
            .Phase           = DeliveryPhase::Hover,
            .Eraser          = event.Eraser,
        };
        // Only where the pen is now matters: a hover still waiting for a busy receiver is replaced, not
        // queued behind, so a slow receiver never fills the queue with old positions.
        if (_size != 0U)
        {
            auto &last{_deliveries()[(_head + _size - 1U) % _capacity]};
            if (last.Phase == DeliveryPhase::Hover)
            {
                const auto slot{last.Slot};
                last      = hover;
                last.Slot = slot;
                _drain();
                return;
            }
        }
        if (_size == _capacity || !_enqueue(hover))
        {
            return;
        }
        _hovering = true;
        _drain();
    }

    std::uint16_t AppleDeliveryCore::Capabilities() const noexcept
    {
        return _capabilities;
    }

    std::uint32_t AppleDeliveryCore::QueueCapacity() const noexcept
    {
        return _capacity;
    }

    std::span<Delivery> AppleDeliveryCore::_deliveries() const noexcept
    {
        return {_queue.get(), _queue ? _capacity : 0U};
    }

    bool AppleDeliveryCore::_enqueue(const Delivery &delivery) noexcept
    {
        if (_size == _capacity)
        {
            _fail(DeliveryFailure::Overflow);
            return false;
        }
        const std::uint32_t tail{(_head + _size) % _capacity};
        auto               &queued{_deliveries()[tail]};
        queued      = delivery;
        queued.Slot = tail;
        ++_size;
        return true;
    }

    void AppleDeliveryCore::_drain() noexcept
    {
        while (_started && _size != 0U)
        {
            switch (_target->Receive(_deliveries()[_head]))
            {
                case DeliveryDecision::Accepted:
                    _head = (_head + 1U) % _capacity;
                    --_size;
                    break;
                case DeliveryDecision::Busy:
                    return;
                case DeliveryDecision::Rejected:
                    _head = 0U;
                    _size = 0U;
                    _resetContact();
                    return;
            }
        }
    }

    void AppleDeliveryCore::_learnCapabilities(const CapturedEvent &event) noexcept
    {
        if (event.Pressure != 0.0)
        {
            _capabilities |= Bit(CapturedCapability::Pressure);
        }
        if (event.TiltXRadians != 0.0 || event.TiltYRadians != 0.0)
        {
            _capabilities |= Bit(CapturedCapability::Tilt);
        }
        if (event.TwistRadians != 0.0)
        {
            _capabilities |= Bit(CapturedCapability::Twist);
        }
    }

    void AppleDeliveryCore::_resetContact() noexcept
    {
        _contactOpen  = false;
        _contact      = 0U;
        _batchOrdinal = 0U;
        _sequence     = 0U;
    }

    void AppleDeliveryCore::_fail(const DeliveryFailure failure) noexcept
    {
        _head    = 0U;
        _size    = 0U;
        _started = false;
        _resetContact();
        _target->Failed(failure);
    }
} // namespace lightphi::input::apple_detail
