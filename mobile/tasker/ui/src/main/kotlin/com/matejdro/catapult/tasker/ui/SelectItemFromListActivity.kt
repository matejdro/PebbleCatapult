package com.matejdro.catapult.tasker.ui

import com.matejdro.catapult.tasker.ui.screens.list.SelectItemFromListScreenKey
import si.inova.kotlinova.navigation.screenkeys.ScreenKey

class SelectItemFromListActivity : TaskerConfigurationActivity() {
   override fun getInitialHistory(): List<ScreenKey> {
      return listOf(SelectItemFromListScreenKey)
   }
}
