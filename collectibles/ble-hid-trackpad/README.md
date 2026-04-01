# BLE HID Trackpad & Keyboard Emulator (`ad0001`)

**Status:** Working Hardware-Control Prototype  
**Stack:** Android (Kotlin) · `BluetoothHidDevice` Profile · Composite HID Descriptors

Turns an Android phone in landscape mode into a wireless **Bluetooth HID composite Mouse + Keyboard** for a PC or Mac — no desktop companion software required.

## Highlights

* **Composite HID Descriptor (`BluetoothController.kt`):** Registers both Keyboard (`Report ID: 1`) and Mouse (`Report ID: 2`) over Android's `BluetoothHidDevice` API on a dedicated background executor thread with last-host auto-wakeup.
* **60 FPS Sub-Pixel Accumulator (`MainActivity.kt`):** Accumulates fractional touch deltas (`remainderX`, `remainderY`, `remainderScroll`) and clamps/drains unified reports within signed 8-bit `[-127, 127]` HID bounds with backpressure retry (`16 ms` / `32 ms`).
* **Termux Keystroke Bridge (`TermuxReceiver.kt`):** Broadcast receiver listening on `com.ad0001.INJECT_KEY` to inject scripted keystrokes over Bluetooth HID from Termux.

![HID Emulator](assets/hid-emulator.png)
