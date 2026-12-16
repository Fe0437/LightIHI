/**
 * Proves the macOS backend turns AppKit trackpad gesture values into what the C++ side expects.
 *
 * AppKit cannot build a magnify or rotate event, so the translation is checked on plain values.
 * Which events reach it, over which view, is left to a person with a trackpad.
 */
import AppKit
import LightIHIMacOSCapture

private let location = CGPoint(x: 12, y: 34)

/// The translation of one gesture event at `location`.
///
/// Its signature names CapturedGesture before any call returns one. Swift 6.4 otherwise hides the
/// first function it meets that returns an optional C++ value, as if it were `@_spi`.
private func translate(_ type: NSEvent.EventType, _ phase: NSEvent.Phase, magnification: Double = 0,
                       degrees: Double = 0, timestamp: Double = 0) -> CapturedGesture?
{
    capturedGesture(type: type, phase: phase, magnification: magnification, degrees: degrees,
                    timestamp: timestamp, at: location)
}

/// One failure message for each translation that is not as expected.
private func failures() -> [String] {
    var failures: [String] = []
    func expect(_ condition: Bool, _ message: String) {
        if !condition {
            failures.append(message)
        }
    }

    let pinch = translate(.magnify, .changed, magnification: 0.25, timestamp: 2.0)
    expect(pinch?.Kind == .Pinch && pinch?.Phase == .Update && pinch?.Amount == 1.25,
           "a 0.25 magnification is a 1.25 scale")
    expect(pinch?.TimeNanoseconds == 2_000_000_000 && pinch?.X == 12 && pinch?.Y == 34,
           "a gesture keeps its time and place")

    let turn = translate(.rotate, .began, degrees: 90)
    expect(turn?.Kind == .Rotate && turn?.Phase == .Begin && abs((turn?.Amount ?? 0) + .pi / 2) < 1e-12,
           "AppKit's 90 degrees counter-clockwise is a quarter turn of -pi/2 clockwise on the screen")

    expect(translate(.magnify, .ended)?.Phase == .End && translate(.rotate, .cancelled)?.Phase == .Cancel,
           "an ended or cancelled gesture keeps its phase")
    expect(translate(.smartMagnify, [])?.Kind == .DoubleTap, "a smart magnify is a double tap")
    expect(translate(.magnify, .stationary) == nil, "resting fingers report nothing")
    expect(translate(.magnify, .mayBegin) == nil, "fingers that may start a gesture report nothing")
    expect(translate(.swipe, .began) == nil, "a swipe is no gesture LightIHI reports")
    return failures
}

let found = failures()
for failure in found {
    print(failure)
}
exit(found.isEmpty ? 0 : 1)
