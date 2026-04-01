package com.example.ad0001



import android.annotation.SuppressLint
import android.bluetooth.BluetoothAdapter
import android.bluetooth.BluetoothDevice
import android.bluetooth.BluetoothHidDevice
import android.bluetooth.BluetoothHidDeviceAppSdpSettings
import android.bluetooth.BluetoothManager
import android.bluetooth.BluetoothProfile
import android.content.Context
import android.util.Log
import java.util.concurrent.Executors

@SuppressLint("MissingPermission")
object BluetoothController {

    private const val TAG = "OpenSink_Controller"

    // The engine that actually sends the bytes
    private var hidDeviceProxy: BluetoothHidDevice? = null

    // The PC or Mac we are currently talking to
    private var connectedHost: BluetoothDevice? = null

    // Auto-Wakeup logic: Remember the PC even if the fast lane closes
    private var lastKnownHost: BluetoothDevice? = null

    // Background thread to prevent Android from garbage-collecting the connection
    private val hidExecutor = Executors.newSingleThreadExecutor()

    // The MASTER COMBO BLUEPRINT: Keyboard (Report ID: 1) + Mouse (Report ID: 2)
    private val compositeDescriptor = intArrayOf(
        // --- KEYBOARD SECTION (Report ID: 1) ---
        0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,
        0x85, 0x01, // <--- MAGIC TAG: ID 1
        0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00,
        0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
        0x95, 0x01, 0x75, 0x08, 0x81, 0x01, 0x95, 0x05,
        0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05,
        0x91, 0x02, 0x95, 0x01, 0x75, 0x03, 0x91, 0x01,
        0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65,
        0x05, 0x07, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00,
        0xC0,

        // --- MOUSE SECTION (Report ID: 2) ---
        0x05, 0x01, 0x09, 0x02, 0xA1, 0x01,
        0x85, 0x02, // <--- MAGIC TAG: ID 2
        0x09, 0x01, 0xA1, 0x00, 0x05, 0x09, 0x19, 0x01,
        0x29, 0x03, 0x15, 0x00, 0x25, 0x01, 0x95, 0x03,
        0x75, 0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x05,
        0x81, 0x03, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
        0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x02,
        0x81, 0x06, 0xC0, 0xC0
    ).map { it.toByte() }.toByteArray()

    // This listens for connection events from the PC
    private val hidCallback = object : BluetoothHidDevice.Callback() {
        override fun onConnectionStateChanged(device: BluetoothDevice, state: Int) {
            when (state) {
                BluetoothProfile.STATE_CONNECTED -> {
                    Log.d(TAG, "SUCCESS! PC Connected the HID channel: ${device.name}")
                    connectedHost = device
                    lastKnownHost = device // Save it for Auto-Wakeup
                }
                BluetoothProfile.STATE_DISCONNECTED -> {
                    Log.e(TAG, "PC abruptly closed the HID channel.")
                    connectedHost = null
                }
                BluetoothProfile.STATE_CONNECTING -> Log.w(TAG, "PC is trying to open HID channel...")
                BluetoothProfile.STATE_DISCONNECTING -> Log.w(TAG, "PC is actively closing HID channel...")
            }
        }
    }

    fun initialize(context: Context) {
        val bluetoothManager = context.getSystemService(Context.BLUETOOTH_SERVICE) as BluetoothManager
        val adapter = bluetoothManager.adapter

        if (adapter == null || !adapter.isEnabled) {
            Log.e(TAG, "Bluetooth is off or not supported!")
            return
        }

        Log.d(TAG, "Asking OS for HID Proxy...")

        adapter.getProfileProxy(context, object : BluetoothProfile.ServiceListener {
            override fun onServiceConnected(profile: Int, proxy: BluetoothProfile) {
                if (profile == BluetoothProfile.HID_DEVICE) {
                    Log.d(TAG, "HID Proxy acquired! Registering OpenSink as a Combo Device...")
                    hidDeviceProxy = proxy as BluetoothHidDevice

                    val sdp = BluetoothHidDeviceAppSdpSettings(
                        "OpenSink Controller",
                        "Android HID Combo Emulator",
                        "OpenSink",
                        BluetoothHidDevice.SUBCLASS1_COMBO.toByte(), // Changed to COMBO!
                        compositeDescriptor // Using the new dual-blueprint
                    )

                    hidDeviceProxy?.registerApp(sdp, null, null, hidExecutor, hidCallback)
                }
            }

            override fun onServiceDisconnected(profile: Int) {
                Log.e(TAG, "HID Proxy lost!")
                hidDeviceProxy = null
            }
        }, BluetoothProfile.HID_DEVICE)
    }


    // --- KEYBOARD FUNCTIONS (Report ID: 1) ---
    // --- THE TERMUX BRIDGE (Macro Keystroke) ---


    // Fired the moment your finger touches the glass
    // --- STATE TRACKING MEMORY ---
    // Remembers what is currently being pressed so we can combine keys!
    private var activeModifiers: Byte = 0x00
    private val activeKeys = mutableSetOf<Byte>()

    // --- THE MASTER HEX DICTIONARY ---
    private fun getKeyCode(key: String): Byte {
        // We only care about the uppercase letter or the raw string from XML
        return when (key.uppercase()) {
            // Letters (0x04 to 0x1D)
            "A" -> 0x04; "B" -> 0x05; "C" -> 0x06; "D" -> 0x07; "E" -> 0x08
            "F" -> 0x09; "G" -> 0x0A; "H" -> 0x0B; "I" -> 0x0C; "J" -> 0x0D
            "K" -> 0x0E; "L" -> 0x0F; "M" -> 0x10; "N" -> 0x11; "O" -> 0x12
            "P" -> 0x13; "Q" -> 0x14; "R" -> 0x15; "S" -> 0x16; "T" -> 0x17
            "U" -> 0x18; "V" -> 0x19; "W" -> 0x1A; "X" -> 0x1B; "Y" -> 0x1C
            "Z" -> 0x1D

            // Numbers & Dual Symbols (Matching your exact XML stacked text)
            "!\n1" -> 0x1E; "@\n2" -> 0x1F; "#\n3" -> 0x20; "$\n4" -> 0x21
            "%\n5" -> 0x22; "^\n6" -> 0x23; "&\n7" -> 0x24; "*\n8" -> 0x25
            "(\n9" -> 0x26; ")\n0" -> 0x27

            // Standard Control Keys
            "ENTER" -> 0x28; "ESC" -> 0x29; "BACKSPACE" -> 0x2A
            "TAB" -> 0x2B; "SPACE" -> 0x2C; "DEL" -> 0x4C; "CAPS •" -> 0x39

            // Punctuation (Matching your XML)
            "_\n-" -> 0x2D; "+\n=" -> 0x2E; "{\n[" -> 0x2F; "}\n]" -> 0x30
            "|\n\\" -> 0x31; ":\n;" -> 0x33; "\"\n'" -> 0x34; "~\n`" -> 0x35
            "<\n," -> 0x36; ">\n." -> 0x37; "?\n/" -> 0x38

            // Arrow Keys
            "▶" -> 0x4F; "◀" -> 0x50; "▼" -> 0x51; "▲" -> 0x52

            else -> 0x00 // Unknown key
        }
    }

    private fun getModifierCode(key: String): Byte {
        return when (key.uppercase()) {
            "CTRL" -> 0x01   // Left Control
            "SHIFT" -> 0x02  // Left Shift
            "ALT", "OPT" -> 0x04   // Left Alt
            "CMD" -> 0x08    // Left GUI (Windows/Command Key)
            else -> 0x00
        }
    }

    // --- KEYBOARD FUNCTIONS (Report ID: 1) ---

    fun sendKeyDown(key: String) {
        if (hidDeviceProxy == null || connectedHost == null) return

        val modCode = getModifierCode(key)
        val keyCode = getKeyCode(key)

        // 1. Update our memory state
        if (modCode > 0) {
            // Bitwise OR: Adds the modifier to the active pile
            activeModifiers = (activeModifiers.toInt() or modCode.toInt()).toByte()
        } else if (keyCode > 0) {
            activeKeys.add(keyCode)
        }

        // 2. Transmit the updated state
        transmitKeyboardState()
    }

    fun sendKeyUp(key: String) {
        if (hidDeviceProxy == null || connectedHost == null) return

        val modCode = getModifierCode(key)
        val keyCode = getKeyCode(key)

        // 1. Remove the key from memory
        if (modCode > 0) {
            // Bitwise AND with INVERSE: Removes the specific modifier
            activeModifiers = (activeModifiers.toInt() and modCode.toInt().inv()).toByte()
        } else if (keyCode > 0) {
            activeKeys.remove(keyCode)
        }

        // 2. Transmit the updated state
        transmitKeyboardState()
    }

    // Termux uses this to fire a complete down/up sequence instantly
    fun sendKeystroke(key: String) {
        sendKeyDown(key)
        sendKeyUp(key) // We can now safely pass the key directly!
    }

    // --- THE TRANSMITTER ---
    private fun transmitKeyboardState() {
        val report = ByteArray(8)

        // Byte 0: Modifiers
        report[0] = activeModifiers

        // Bytes 2-7: Active Keys (Up to 6 at once)
        var index = 2
        for (keyCode in activeKeys) {
            if (index >= 8) break // HID only supports 6 standard keys simultaneously
            report[index] = keyCode
            index++
        }

        hidDeviceProxy?.sendReport(connectedHost, 1, report)
    }

    // --- MOUSE FUNCTIONS (Report ID: 2) ---
    // --- MOUSE STATE MEMORY ---
    var isLeftClickActive = false
    var isRightClickActive = false

    // --- THE MASTER MOUSE ENGINE ---
    fun sendMouseReport(dx: Int, dy: Int, dScroll: Int): Boolean {
        if (hidDeviceProxy == null || connectedHost == null) return false

        // 1. Compile the active button state
        var buttonState: Byte = 0x00
        if (isLeftClickActive) buttonState = (buttonState.toInt() or 0x01).toByte()
        if (isRightClickActive) buttonState = (buttonState.toInt() or 0x02).toByte()

        // 2. Build the unified 4-byte envelope
        val report = ByteArray(4)
        report[0] = buttonState       // Byte 0: Buttons
        report[1] = dx.toByte()       // Byte 1: X movement
        report[2] = dy.toByte()       // Byte 2: Y movement
        report[3] = dScroll.toByte()  // Byte 3: Scroll wheel

        return hidDeviceProxy?.sendReport(connectedHost, 2, report) ?: false
    }

    // --- THE CLICK HELPER ---
    // Simulates a rapid physical tap without us needing to rewrite the UI loop
    fun sendMouseClick(isLeftClick: Boolean, isRightClick: Boolean) {
        // Tap Down
        isLeftClickActive = isLeftClick
        isRightClickActive = isRightClick
        sendMouseReport(0, 0, 0)

        // Tap Up (Release)
        isLeftClickActive = false
        isRightClickActive = false
        sendMouseReport(0, 0, 0)
    }
}