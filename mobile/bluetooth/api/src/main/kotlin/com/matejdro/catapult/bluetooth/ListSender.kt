package com.matejdro.catapult.bluetooth

import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.flow.Flow

interface ListSender {
   fun setActiveList(activeList: ActiveList)

   fun peekActiveList(): Flow<ActiveList?>

   fun consumeActiveList(): ActiveList?

   data class ActiveList(val entries: List<String>, val resultDeferred: CompletableDeferred<Int>)
}
