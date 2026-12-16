/**
 * Installs AppKit trackpad gesture capture and forwards framework-free values to C++.
 */
import AppKit
import LightIHIAppleInterop

// Only the functions marked @_expose(Cxx) reach the generated C++ header; the rest of this file
// names AppKit types C++ cannot spell.
public typealias CapturedGesture = lightihi.gesture.apple_detail.CapturedGesture
public typealias CapturedGestureKind = lightihi.gesture.apple_detail.CapturedGestureKind
public typealias CapturedGesturePhase = lightihi.gesture.apple_detail.CapturedGesturePhase

/// The phase AppKit's gesture phase stands for, or nil for one LightIHI does not report, such as
/// fingers that rest without moving.
private func capturedGesturePhase(_ phase: NSEvent.Phase) -> CapturedGesturePhase? {
    if phase.contains(.began) {
        return .Begin
    }
    if phase.contains(.changed) {
        return .Update
    }
    if phase.contains(.ended) {
        return .End
    }
    if phase.contains(.cancelled) {
        return .Cancel
    }
    return nil
}

/// The gesture one AppKit gesture event stands for, or nil for an event LightIHI ignores.
///
/// AppKit reports a pinch as the change of the fingers' spread, 0 for none, and a turn in degrees
/// counter-clockwise. LightIHI reports the scale, 1 for none, and radians clockwise on the screen,
/// as the location's y grows downwards.
///
/// - Parameters:
///   - type: `.magnify`, `.rotate` or `.smartMagnify`.
///   - phase: The event's phase; a double tap has none.
///   - magnification: The event's magnification, read only for a pinch.
///   - degrees: The event's rotation, read only for a turn.
///   - timestamp: Seconds since system start.
///   - location: The event position with the origin at the top left of the content view.
public func capturedGesture(type: NSEvent.EventType, phase: NSEvent.Phase, magnification: Double,
                            degrees: Double, timestamp: Double, at location: CGPoint) -> CapturedGesture?
{
    var captured = CapturedGesture()
    switch type {
    case .magnify:
        guard let gesturePhase = capturedGesturePhase(phase) else {
            return nil
        }
        captured.Kind = .Pinch
        captured.Phase = gesturePhase
        captured.Amount = 1.0 + magnification
    case .rotate:
        guard let gesturePhase = capturedGesturePhase(phase) else {
            return nil
        }
        captured.Kind = .Rotate
        captured.Phase = gesturePhase
        captured.Amount = -degrees * (.pi / 180.0)
    case .smartMagnify:
        captured.Kind = .DoubleTap
    default:
        return nil
    }
    captured.TimeNanoseconds = UInt64(max(timestamp, 0.0) * 1_000_000_000.0)
    captured.X = location.x
    captured.Y = location.y
    return captured
}

private final class MacOSGestureMonitor {
    private let sink: UnsafeMutablePointer<lightihi.gesture.apple_detail.AppleGestureSink>
    private var eventMonitor: Any?
    /// The gestures that began over the content view, whose later reports go on wherever the pointer is.
    private var activeTypes: Set<NSEvent.EventType.RawValue> = []

    init(sink: UnsafeMutableRawPointer) {
        self.sink = sink.assumingMemoryBound(to: lightihi.gesture.apple_detail.AppleGestureSink.self)
    }

    func start() -> Bool {
        guard Thread.isMainThread, NSApp != nil, eventMonitor == nil else {
            return false
        }
        eventMonitor = NSEvent.addLocalMonitorForEvents(matching: [.magnify, .rotate, .smartMagnify]) {
            [weak self] event in
            self?.capture(event)
            return event
        }
        return eventMonitor != nil
    }

    func stop() {
        guard Thread.isMainThread else {
            return
        }
        if let eventMonitor {
            NSEvent.removeMonitor(eventMonitor)
            self.eventMonitor = nil
        }
        activeTypes.removeAll()
    }

    /// Deliver a gesture that starts over the content view, and the rest of one that did.
    private func capture(_ event: NSEvent) {
        let isPinch = event.type == .magnify
        let isTurn = event.type == .rotate
        guard let captured = capturedGesture(
            type: event.type, phase: event.phase,
            magnification: isPinch ? Double(event.magnification) : 0.0,
            degrees: isTurn ? Double(event.rotation) : 0.0,
            timestamp: event.timestamp, at: topLeftLocation(event))
        else {
            return
        }
        if captured.Kind == .DoubleTap || captured.Phase == .Begin {
            guard isOverContent(event) else {
                return
            }
        } else if !activeTypes.contains(event.type.rawValue) {
            return
        }
        if captured.Kind != .DoubleTap {
            if captured.Phase == .Begin {
                activeTypes.insert(event.type.rawValue)
            } else if captured.Phase == .End || captured.Phase == .Cancel {
                activeTypes.remove(event.type.rawValue)
            }
        }
        sink.pointee.Submit(captured)
    }
}

@_expose(Cxx)
public func createAppleGestureMonitor(_ sink: UnsafeMutableRawPointer) -> UnsafeMutableRawPointer {
    Unmanaged.passRetained(MacOSGestureMonitor(sink: sink)).toOpaque()
}

@_expose(Cxx)
public func startAppleGestureMonitor(_ pointer: UnsafeMutableRawPointer) -> Bool {
    Unmanaged<MacOSGestureMonitor>.fromOpaque(pointer).takeUnretainedValue().start()
}

@_expose(Cxx)
public func stopAppleGestureMonitor(_ pointer: UnsafeMutableRawPointer) {
    Unmanaged<MacOSGestureMonitor>.fromOpaque(pointer).takeUnretainedValue().stop()
}

@_expose(Cxx)
public func destroyAppleGestureMonitor(_ pointer: UnsafeMutableRawPointer) {
    Unmanaged<MacOSGestureMonitor>.fromOpaque(pointer).release()
}
