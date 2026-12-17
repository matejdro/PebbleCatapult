package com.matejdro.catapult.bluetooth.modules

import com.matejdro.catapult.bluetooth.FakeListSender
import com.matejdro.catapult.bluetooth.ListSender
import com.matejdro.catapult.bluetooth.api.WATCHAPP_UUID
import com.matejdro.pebble.bluetooth.common.PacketQueue
import com.matejdro.pebble.bluetooth.common.test.FakePebbleSender
import com.matejdro.pebble.bluetooth.common.test.sentData
import io.kotest.matchers.collections.shouldBeEmpty
import io.kotest.matchers.collections.shouldHaveSize
import io.kotest.matchers.shouldBe
import io.rebble.pebblekit2.common.model.PebbleDictionaryItem
import io.rebble.pebblekit2.common.model.WatchIdentifier
import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.launch
import kotlinx.coroutines.test.TestScope
import kotlinx.coroutines.test.runCurrent
import kotlinx.coroutines.test.runTest
import org.junit.jupiter.api.Test
import si.inova.kotlinova.core.test.time.virtualTimeProvider

class ListSenderModuleTest {
   private val scope = TestScope()

   private val listSender = FakeListSender()
   private val sender = FakePebbleSender(scope.virtualTimeProvider())
   private val watch = WatchIdentifier("watch")
   private val packetQueue = PacketQueue(sender, watch, WATCHAPP_UUID)

   private val listSenderModule = ListSenderModule(scope.backgroundScope, packetQueue, listSender)

   @Test
   fun `Do not do anything by default`() = scope.runTest {
      init()

      listSenderModule.onWatchConnected(255)
      runCurrent()

      sender.sentData.shouldBeEmpty()
   }

   @Test
   fun `Send list packet when new list appears`() = scope.runTest {
      init()

      listSender.setActiveList(ListSender.ActiveList(listOf("A", "B", "C"), CompletableDeferred()))
      listSenderModule.onWatchConnected(255)
      runCurrent()

      sender.sentData shouldBe listOf(
         mapOf(
            0u to PebbleDictionaryItem.UInt8(5),
            1u to PebbleDictionaryItem.Bytes(
               byteArrayOf(
                  // Number of items
                  3,

                  // Items
                  'A'.code.toByte(),
                  0,
                  // Items
                  'B'.code.toByte(),
                  0,
                  // Items
                  'C'.code.toByte(),
                  0,
               )
            )
         )
      )
   }

   @Test
   fun `Send list packet when new list appears after watch connects`() = scope.runTest {
      init()

      listSenderModule.onWatchConnected(255)
      runCurrent()

      listSender.setActiveList(ListSender.ActiveList(listOf("A", "B", "C"), CompletableDeferred()))
      runCurrent()

      sender.sentPackets.shouldHaveSize(1)
   }

   @Test
   fun `Trim list to the max watch buffer size`() = scope.runTest {
      init()

      listSender.setActiveList(ListSender.ActiveList(listOf("A", "Hello", "World"), CompletableDeferred()))
      listSenderModule.onWatchConnected(23)
      runCurrent()

      sender.sentData shouldBe listOf(
         mapOf(
            0u to PebbleDictionaryItem.UInt8(5),
            1u to PebbleDictionaryItem.Bytes(
               byteArrayOf(
                  // Number of items
                  2,

                  // Items
                  'A'.code.toByte(),
                  0,
                  // Items
                  'H'.code.toByte(),
                  'e'.code.toByte(),
                  'l'.code.toByte(),
                  0,
               )
            )
         )
      )
   }

   @Test
   fun `Ignore unrelated packets`() = scope.runTest {
      init()

      val resultDeferred = CompletableDeferred<Int>()
      listSender.setActiveList(ListSender.ActiveList(listOf("A", "B", "C"), resultDeferred))
      listSenderModule.onWatchConnected(23)
      runCurrent()

      listSenderModule.onPacketReceived(
         mapOf(
            0u to PebbleDictionaryItem.UInt32(2u),
            1u to PebbleDictionaryItem.UInt32(2),
         )
      )

      resultDeferred.isCompleted shouldBe false
   }

   @Test
   fun `trigger list deferrable when receiving list item selected packet`() = scope.runTest {
      init()

      val resultDeferred = CompletableDeferred<Int>()
      listSender.setActiveList(ListSender.ActiveList(listOf("A", "B", "C"), resultDeferred))
      listSenderModule.onWatchConnected(23)
      runCurrent()

      listSenderModule.onPacketReceived(
         mapOf(
            0u to PebbleDictionaryItem.UInt32(6u),
            1u to PebbleDictionaryItem.UInt32(2),
         )
      )

      resultDeferred.getCompleted() shouldBe 2
   }

   private fun init() {
      scope.backgroundScope.launch { packetQueue.runQueue() }
   }
}
