# Package map

This table is the complete LightIHI package inventory.

| Package and target | Path | Responsibility | Dependencies | Status |
|---|---|---|---|---|
| Pen contract · `LightIHI::LightIHI` · `lightihi.pen` | `source/pen` | Re-export capability, sample, source-delivery, and validation partitions as one stable input API | C++23 standard library | Implemented |
| Gesture contract · `LightIHI::LightIHI` · `lightihi.gesture` | `source/gesture` | Define pinch, turn and double-tap gestures, their validity, and the gesture source and receiver | C++23 standard library | Implemented |
| Fake backend · `LightIHI::FakeBackend` · `lightihi.backend.fake` | `source/backend_fake` | Re-export the pen and gesture contracts and provide the preallocated scripted pen source and the scripted gesture source | Pen and gesture contracts, Microsoft GSL | Implemented |
| Shared Apple input delivery · private `LightIHIAppleInput` | `source/backend_apple` | Normalize Apple adapter values into contacts and retain bounded deliveries across busy retries; carry captured gestures to C++ | C++23 standard library, Microsoft GSL | Implemented |
| macOS backend · `LightIHI::Backend` · `lightihi.backend` | `source/backend_macos` | Re-export the pen and gesture contracts and capture modern AppKit tablet events and trackpad gestures through Swift | Pen and gesture contracts, shared Apple delivery, Microsoft GSL, Swift, AppKit | Implemented |
| iOS backend · future `LightIHI::Backend` · future `lightihi.backend` | Not present | Attach UIKit touch capture to an application-owned view and reuse shared Apple delivery | Input contract, shared Apple delivery, Swift, UIKit | Future |
