package com.mochi.companion.data

import android.content.Context
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import android.net.wifi.WifiManager

class MochiDiscovery(context: Context) {
    private val nsd = context.getSystemService(Context.NSD_SERVICE) as? NsdManager
    private val wifiManager = context.applicationContext.getSystemService(Context.WIFI_SERVICE) as? WifiManager
    private var multicastLock: WifiManager.MulticastLock? = null
    private var listener: NsdManager.DiscoveryListener? = null

    fun startDiscovery(onFound: (DiscoveredDevice) -> Unit, onError: (String) -> Unit) {
        stopDiscovery()
        val mgr = nsd ?: run {
            onError("mDNS discovery unavailable on this device")
            return
        }
        runCatching {
            multicastLock = wifiManager?.createMulticastLock("mochi_nsd_lock")?.apply {
                setReferenceCounted(true)
                acquire()
            }
        }

        val discListener = object : NsdManager.DiscoveryListener {
            override fun onDiscoveryStarted(regType: String) {}

            override fun onServiceFound(service: NsdServiceInfo) {
                if (!service.serviceType.contains("_http")) return
                @Suppress("DEPRECATION")
                mgr.resolveService(service, object : NsdManager.ResolveListener {
                    override fun onResolveFailed(serviceInfo: NsdServiceInfo, errorCode: Int) {}
                    override fun onServiceResolved(serviceInfo: NsdServiceInfo) {
                        @Suppress("DEPRECATION")
                        val hostAddr = serviceInfo.host?.hostAddress ?: return
                        onFound(
                            DiscoveredDevice(
                                serviceName = serviceInfo.serviceName,
                                host = hostAddr,
                                port = serviceInfo.port
                            )
                        )
                    }
                })
            }

            override fun onServiceLost(service: NsdServiceInfo) {}
            override fun onDiscoveryStopped(serviceType: String) {}

            override fun onStartDiscoveryFailed(serviceType: String, errorCode: Int) {
                onError("mDNS discovery failed ($errorCode)")
                stopDiscovery()
            }

            override fun onStopDiscoveryFailed(serviceType: String, errorCode: Int) {
                stopDiscovery()
            }
        }

        listener = discListener
        runCatching {
            mgr.discoverServices("_http._tcp.", NsdManager.PROTOCOL_DNS_SD, discListener)
        }.onFailure {
            onError(it.message ?: "NSD error")
        }
    }

    fun stopDiscovery() {
        listener?.let { l ->
            runCatching { nsd?.stopServiceDiscovery(l) }
        }
        listener = null
        runCatching {
            if (multicastLock?.isHeld == true) multicastLock?.release()
        }
        multicastLock = null
    }
}
