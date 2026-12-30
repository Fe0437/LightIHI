/**
 * Where an AppKit event lies on its window's content view, as every LightIHI source reports it, and whether the window
 * itself takes it.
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

/// Whether a press at `location` resizes a window whose frame is `size`, both in points from the frame's bottom left.
///
/// AppKit names no such area. It resizes from about 3 points inside an edge and about 14 along it at a corner, as
/// measured on macOS 27; a little more is taken here, so that a press meant for the border never reaches the content.
public func isOnResizeBorder(_ location: CGPoint, size: CGSize) -> Bool {
    let edge = 6.0
    let corner = 22.0
    let toSide = min(location.x, size.width - location.x)
    let toEnd = min(location.y, size.height - location.y)
    return min(toSide, toEnd) < edge || toSide + toEnd < corner
}

/// Whether the event is for what the window shows, not for the window: its title bar moves it and its border resizes it.
func isForContent(_ event: NSEvent) -> Bool {
    guard let window = event.window, isOverContent(event) else {
        return false
    }
    let canResize = window.styleMask.contains(.resizable) && !window.styleMask.contains(.fullScreen)
    return !canResize || !isOnResizeBorder(event.locationInWindow, size: window.frame.size)
}
