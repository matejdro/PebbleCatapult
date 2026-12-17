package com.matejdro.catapult.bluetooth.modules

import io.rebble.pebblekit2.common.model.PebbleDictionary
import io.rebble.pebblekit2.common.model.ReceiveResult

interface WatchappConnectionModule {
   suspend fun onPacketReceived(data: PebbleDictionary): ReceiveResult?
   fun onWatchConnected(watchBufferSize: Int)
}
