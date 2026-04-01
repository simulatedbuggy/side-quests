package com.example.ad0001


import android.annotation.SuppressLint
import android.content.pm.ActivityInfo
import android.os.Bundle
import android.view.MotionEvent
import android.view.View
import android.widget.Button
import androidx.appcompat.app.AppCompatActivity
import com.google.android.material.floatingactionbutton.FloatingActionButton
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat
import kotlin.collections.minusAssign
import kotlin.collections.plusAssign
import kotlin.text.compareTo
import kotlin.text.toInt
import kotlin.times
import android.widget.LinearLayout

class MainActivity : AppCompatActivity() {

    // Variables to remember where the finger was a millisecond ago
    // Hardware tracking
    private var previousX = 0f
    private var previousY = 0f

    // The "Sub-Pixel Bucket" to prevent jitter
    private var remainderX = 0f
    private var remainderY = 0f

    private var remainderScroll = 0f

    // The "Transmission Bucket" to prevent dropped frames
    private var unsentDx = 0
    private var unsentDy = 0

    // Gesture Tracking Math
    private var startTouchTime = 0L
    private var startTouchX = 0f
    private var startTouchY = 0f
    private var maxPointers = 1

    // Scroll Bucket
    private var unsentScroll = 0

    // --- THE TRANSMITTER LOOP (60 FPS) ---
    private val handler = android.os.Handler(android.os.Looper.getMainLooper())
    private var isTransmitting = false

    // --- THE INTELLIGENT TRANSMITTER LOOP ---
    // --- THE UNIFIED TRANSMITTER LOOP ---
    private val transmitRunnable = object : Runnable {
        override fun run() {
            // Check if there is ANY data in ANY bucket
            if (unsentDx != 0 || unsentDy != 0 || unsentScroll != 0) {

                // Cap everything at the 127 byte limit
                val sendX = unsentDx.coerceIn(-127, 127)
                val sendY = unsentDy.coerceIn(-127, 127)
                val sendScroll = unsentScroll.coerceIn(-127, 127)

                // Push the single unified package to the PC
                val isPipeOpen = BluetoothController.sendMouseReport(sendX, sendY, sendScroll)

                if (isPipeOpen) {
                    // Success! Remove exactly what we sent.
                    unsentDx -= sendX
                    unsentDy -= sendY
                    unsentScroll -= sendScroll
                    handler.postDelayed(this, 16)
                } else {
                    // Backpressure! Wait 32ms and try again.
                    handler.postDelayed(this, 32)
                }
            } else {
                handler.postDelayed(this, 16)
            }
        }
    }


    private var lastSendTime = 0L

    // THE DIALS: Tuned for high-refresh rate precision
    private val BASE_SENSITIVITY = 0.6f // Significantly lowered for control
    private val THROTTLE_MS = 15L        // ~166Hz Bluetooth Polling Rate!

    @SuppressLint("ClickableViewAccessibility")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)



        // 1. FORCE LANDSCAPE MODE: Locks the phone horizontally!
        requestedOrientation = ActivityInfo.SCREEN_ORIENTATION_LANDSCAPE
        setContentView(R.layout.activity_main)

        // HIDE THE SYSTEM BARS (Status bar and Navigation bar)
        val windowInsetsController = WindowCompat.getInsetsController(window, window.decorView)
// This makes it so if the user swipes down, the bars appear temporarily, then vanish again
        windowInsetsController.systemBarsBehavior = WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
// Execute the hide command
        windowInsetsController.hide(WindowInsetsCompat.Type.systemBars())


        // 2. Start the Bluetooth Engine
        BluetoothController.initialize(applicationContext)

        // 3. Grab our UI elements from the XML
        val trackpad = findViewById<View>(R.id.trackpad_area)
        val keyboardArea = findViewById<android.widget.LinearLayout>(R.id.keyboard_area)
        val toggleButton = findViewById<FloatingActionButton>(R.id.btn_toggle_mode)

        // State Tracker
        var isTrackpadMode = true

        // 4. THE TOGGLE LOGIC: Hiding and showing layers
        toggleButton.setOnClickListener {
            if (isTrackpadMode) {
                // Switch to Keyboard Mode
                trackpad.visibility = View.GONE
                keyboardArea.visibility = View.VISIBLE
                isTrackpadMode = false
            } else {
                // Switch back to Trackpad Mode
                keyboardArea.visibility = View.GONE
                trackpad.visibility = View.VISIBLE
                isTrackpadMode = true
            }
        }

        // 5. THE KEYBOARD LOGIC
        // THE STATEFUL KEYBOARD LOGIC
        attachListenersToAllButtons(keyboardArea)

        // 6. THE TRACKPAD LOGIC (The Math!)
        trackpad.setOnTouchListener { _, event ->
            // actionMasked is required for multi-touch (2+ fingers)
            when (event.actionMasked) {
                MotionEvent.ACTION_DOWN -> {
                    // 1. Record the exact Anchor Point and Time
                    startTouchTime = System.currentTimeMillis()
                    startTouchX = event.x
                    startTouchY = event.y
                    previousX = event.x
                    previousY = event.y
                    maxPointers = 1
                }

                MotionEvent.ACTION_POINTER_DOWN -> {
                    // A second finger hit the glass!
                    if (event.pointerCount > maxPointers) {
                        maxPointers = event.pointerCount
                    }
                    // Reset previous Y so scrolling doesn't jump
                    previousY = event.y
                }

                MotionEvent.ACTION_MOVE -> {
                    if (event.pointerCount == 1) {
                        // NORMAL MOVEMENT (1 Finger)
                        val rawDx = event.x - previousX
                        val rawDy = event.y - previousY
                        previousX = event.x
                        previousY = event.y

                        unsentDx += (rawDx * BASE_SENSITIVITY).toInt()
                        unsentDy += (rawDy * BASE_SENSITIVITY).toInt()

                    } else if (event.pointerCount == 2) {
                        // --- SCROLLING (2 Fingers) ---
                        val rawDy = event.y - previousY
                        previousY = event.y

                        // 1. Calculate the exact fractional movement
                        // Note: If scrolling feels "backwards", change this to (rawDy / -5f)
                        val exactScroll = (rawDy / 5f) + remainderScroll

                        // 2. Extract the solid whole number
                        val intScroll = exactScroll.toInt()

                        // 3. Save the leftover decimals for the next millisecond!
                        remainderScroll = exactScroll - intScroll

                        // 4. Dump the whole number into the transmission bucket
                        unsentScroll += intScroll
                    }
                }

                MotionEvent.ACTION_UP -> {
                    // The finger lifted! Was it a tap or a swipe?
                    val timeDelta = System.currentTimeMillis() - startTouchTime
                    val distanceX = Math.abs(event.x - startTouchX)
                    val distanceY = Math.abs(event.y - startTouchY)

                    // If it was faster than 200ms and barely moved, it's a Tap!
                    if (timeDelta < 200 && distanceX < 15 && distanceY < 15) {
                        if (maxPointers == 1) {
                            // Single Finger Tap = Left Click
                            BluetoothController.sendMouseClick(isLeftClick = true, isRightClick = false)
                        } else if (maxPointers == 2) {
                            // Two Finger Tap = Right Click
                            BluetoothController.sendMouseClick(isLeftClick = false, isRightClick = true)
                        }
                    }
                }
            }
            true
        }
    }

    override fun onResume() {
        super.onResume()
        // Start the 60fps loop when the app is on screen
        if (!isTransmitting) {
            handler.post(transmitRunnable)
            isTransmitting = true
        }
    }

    override fun onPause() {
        super.onPause()
        // Stop the loop if the user minimizes the app
        handler.removeCallbacks(transmitRunnable)
        isTransmitting = false
    }
    private fun processMovement(currentX: Float, currentY: Float) {
        val rawDx = currentX - previousX
        val rawDy = currentY - previousY

        previousX = currentX
        previousY = currentY

        // Apply Sensitivity
        val exactX = (rawDx * BASE_SENSITIVITY) + remainderX
        val exactY = (rawDy * BASE_SENSITIVITY) + remainderY

        val intX = exactX.toInt()
        val intY = exactY.toInt()

        remainderX = exactX - intX
        remainderY = exactY - intY

        // Dump the movement into the bucket.
        // Notice we DO NOT call BluetoothController here anymore!
        unsentDx += intX
        unsentDy += intY
    }
    // This function digs through any layout and finds every single button
    private fun attachListenersToAllButtons(view: android.view.View) {
        if (view is android.widget.Button) {
            // We found a button! Wire it up.
            view.setOnTouchListener { _, event ->
                val keyName = view.text.toString()

                when (event.action) {
                    android.view.MotionEvent.ACTION_DOWN -> {
                        view.isPressed = true
                        BluetoothController.sendKeyDown(keyName)
                    }
                    android.view.MotionEvent.ACTION_UP, android.view.MotionEvent.ACTION_CANCEL -> {
                        view.isPressed = false
                        BluetoothController.sendKeyUp(keyName)
                    }
                }
                true
            }
        } else if (view is android.view.ViewGroup) {
            // We found a folder (LinearLayout). Open it and run this function again on everything inside!
            for (i in 0 until view.childCount) {
                attachListenersToAllButtons(view.getChildAt(i))
            }
        }
    }
}
