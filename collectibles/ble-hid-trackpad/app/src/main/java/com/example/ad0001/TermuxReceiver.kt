package com.example.ad0001

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.util.Log

class TermuxReceiver : BroadcastReceiver() {

    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action == "com.ad0001.INJECT_KEY") {
            val keyToPress = intent.getStringExtra("key_type") ?: ""
            Log.d("OpenSink", "RECEIVER : Caught command from Termux -> $keyToPress")
            BluetoothController.sendKeystroke(keyToPress)

        }

    }
}