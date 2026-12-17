package com.matejdro.catapult.bluetooth.modules

import com.matejdro.catapult.bluetooth.ListSender
import com.matejdro.pebble.bluetooth.common.PacketQueue
import com.matejdro.pebble.bluetooth.common.di.WatchappConnectionScope
import com.matejdro.pebble.bluetooth.common.util.LimitingStringEncoder
import com.matejdro.pebble.bluetooth.common.util.requireUint
import dev.zacsweers.metro.ContributesIntoSet
import io.rebble.pebblekit2.common.model.PebbleDictionary
import io.rebble.pebblekit2.common.model.PebbleDictionaryItem
import io.rebble.pebblekit2.common.model.ReceiveResult
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.flow.filterNotNull
import kotlinx.coroutines.launch
import okio.Buffer
import okio.writeUByte

@ContributesIntoSet(WatchappConnectionScope::class)
class ListSenderModule(
   private val coroutineScope: CoroutineScope,
   private val packetQueue: PacketQueue,
   private val listSender: ListSender,
) : WatchappConnectionModule {
   private val stringEncoder = LimitingStringEncoder()

   @Suppress("MagicNumber") // Magic numbers are the whole point of this function (protocol constants)
   override suspend fun onPacketReceived(data: PebbleDictionary): ReceiveResult? {
      if (data.requireUint(0u) != 6u) {
         return null
      }

      val selectedIndex = data.requireUint(1u)

      val list = listSender.consumeActiveList() ?: return ReceiveResult.Nack
      list.resultDeferred.complete(selectedIndex.toInt())
      return ReceiveResult.Ack
   }

   override fun onWatchConnected(watchBufferSize: Int) {
      coroutineScope.launch {
         @Suppress("MagicNumber", "MissingUseCall") // Magic numbers are the whole point of this function (protocol constants),
         // use call is false positive
         listSender.peekActiveList().filterNotNull().collect { list ->
            val entries = list.entries
            val data = Buffer().use { buffer ->
               buffer.writeUByte(0u) // To be replaced later

               var writtenEntries = 0
               var bytesLeft = watchBufferSize - LIST_PACKET_OVERHEAD

               for (entry in entries.take(UByte.MAX_VALUE.toInt())) {
                  val textData = stringEncoder.encodeSizeLimited(entry, bytesLeft, ellipsize = false)
                  bytesLeft -= textData.encodedString.size
                  bytesLeft -= 1 // null terminator
                  buffer.write(textData.encodedString)
                  buffer.writeByte(0)
                  writtenEntries++

                  if (bytesLeft <= 0) {
                     break
                  }
               }

               buffer.readByteArray().also {
                  it[0] = writtenEntries.toByte()
               }
            }

            packetQueue.sendPacket(
               mapOf(
                  0u to PebbleDictionaryItem.UInt8(5u),
                  1u to PebbleDictionaryItem.Bytes(data),
               )
            )
         }
      }
   }
}

private const val LIST_PACKET_OVERHEAD =
   1 + // Packet header
      7 + 1 + // Packet ID entry
      7 + // Data entry
      1 + // Number of entries
      1 // Final null
