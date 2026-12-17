package com.matejdro.catapult.bluetooth.modules

import io.rebble.pebblekit2.common.model.PebbleDictionary
import io.rebble.pebblekit2.common.model.ReceiveResult

class FakeWatchappConnectionModule : WatchappConnectionModule {
   var packetReceived: PebbleDictionary? = null
   var nextModuleReceivedReturn: ReceiveResult? = null
   var watchConnectedCalled: Boolean = false

   override suspend fun onPacketReceived(data: PebbleDictionary): ReceiveResult? {
      packetReceived = data
      return nextModuleReceivedReturn
   }

   override fun onWatchConnected(watchBufferSize: Int) {
      watchConnectedCalled = true
   }
}
