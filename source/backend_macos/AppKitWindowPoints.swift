/**
 * Where an AppKit event lies on its window's content view, as every LightIHI source reports it.
 */
import AppKit

/// The event position with the origin at the top left of the content view.
///
/// AppKit measures a window from its bottom left and LightIHI reports from the top left, which
/// is what every other backend and every consumer already uses. Converting here keeps that
/// difference inside the one backend that has it.
func topLeftLocation(_ event: NSEvent) -> CGPoint {
    let location = event.locationInWindow
    guard let view = event.window?.contentView else {
        return location
    }
    let inView = view.convert(location, from: nil)
    return view.isFlipped ? inView : CGPoint(x: inView.x, y: view.bounds.height - inView.y)
}

/// Whether the event lies over the content view of its window.
func isOverContent(_ event: NSEvent) -> Bool {
    guard let view = event.window?.contentView else {
        return false
    }
    return view.bounds.contains(view.convert(event.locationInWindow, from: nil))
}
