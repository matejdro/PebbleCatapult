package com.matejdro.catapult.bluetooth

import kotlinx.coroutines.flow.Flow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.getAndUpdate

class FakeListSender : ListSender {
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
