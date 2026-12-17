package com.matejdro.catapult.bluetooth.modules

import com.matejdro.catapult.bluetooth.ListSender
import dev.zacsweers.metro.AppScope
import dev.zacsweers.metro.ContributesBinding
import dev.zacsweers.metro.SingleIn
import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.getAndUpdate

@SingleIn(AppScope::class)
@ContributesBinding(AppScope::class)
class ListSenderHolderImpl : ListSender {
   private val listHolder = MutableStateFlow<ListSender.ActiveList?>(null)

   override fun setActiveList(activeList: ListSender.ActiveList) {
      listHolder.value = activeList
   }

   override fun peekActiveList(): Flow<ListSender.ActiveList?> {
      return listHolder
   }

   override fun consumeActiveList(): ListSender.ActiveList? {
      return listHolder.getAndUpdate { null }
   }
}
