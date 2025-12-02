package com.lm.http_proxy

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.net.Proxy
import android.os.Build

/**
 * Helper class to listen for proxy configuration changes on Android.
 * This class registers a BroadcastReceiver and calls back to native code
 * when proxy settings change.
 */
object ProxyChangeListener {
    private var receiver: BroadcastReceiver? = null
    private var nativeCallback: Long = 0
    
    // Load the native library
    init {
        System.loadLibrary("http_proxy")
    }
    
    /**
     * Start listening for proxy changes.
     * @param context Application context
     * @param callbackPtr Native function pointer to call when proxy changes
     * @return true if listener was started successfully
     */
    @JvmStatic
    fun startListening(context: Context, callbackPtr: Long): Boolean {
        if (receiver != null) {
            return true // Already listening
        }
        
        nativeCallback = callbackPtr
        
        receiver = object : BroadcastReceiver() {
            override fun onReceive(context: Context?, intent: Intent?) {
                if (nativeCallback != 0L) {
                    nativeOnProxyChanged(nativeCallback)
                }
            }
        }
        
        val filter = IntentFilter(Proxy.PROXY_CHANGE_ACTION)
        
        return try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
                context.applicationContext.registerReceiver(
                    receiver, 
                    filter,
                    Context.RECEIVER_NOT_EXPORTED
                )
            } else {
                @Suppress("UnspecifiedRegisterReceiverFlag")
                context.applicationContext.registerReceiver(receiver, filter)
            }
            true
        } catch (e: Exception) {
            receiver = null
            false
        }
    }
    
    /**
     * Stop listening for proxy changes.
     * @param context Application context
     */
    @JvmStatic
    fun stopListening(context: Context) {
        receiver?.let {
            try {
                context.applicationContext.unregisterReceiver(it)
            } catch (e: Exception) {
                // Ignore - receiver might not be registered
            }
        }
        receiver = null
        nativeCallback = 0
    }
    
    /**
     * Native method to invoke the callback function pointer.
     */
    @JvmStatic
    private external fun nativeOnProxyChanged(callbackPtr: Long)
}

