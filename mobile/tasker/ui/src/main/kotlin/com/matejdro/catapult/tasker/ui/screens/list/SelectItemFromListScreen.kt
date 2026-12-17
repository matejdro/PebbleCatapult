package com.matejdro.catapult.tasker.ui.screens.list

import android.os.Bundle
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.text.input.TextFieldLineLimits
import androidx.compose.foundation.text.input.TextFieldState
import androidx.compose.foundation.text.input.rememberTextFieldState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Text
import androidx.compose.material3.TextField
import androidx.compose.runtime.Composable
import androidx.compose.runtime.SideEffect
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.unit.dp
import com.airbnb.android.showkase.annotation.ShowkaseComposable
import com.matejdro.catapult.tasker.BundleKeys
import com.matejdro.catapult.tasker.TaskerAction
import com.matejdro.catapult.tasker.TaskerPluginConstants
import com.matejdro.catapult.tasker.ui.R
import com.matejdro.catapult.tasker.ui.TaskerConfigurationActivity
import com.matejdro.catapult.ui.debugging.FullScreenPreviews
import com.matejdro.catapult.ui.debugging.PreviewTheme
import kotlinx.serialization.Serializable
import si.inova.kotlinova.core.activity.requireActivity
import si.inova.kotlinova.navigation.screenkeys.ScreenKey
import si.inova.kotlinova.navigation.screens.InjectNavigationScreen
import si.inova.kotlinova.navigation.screens.Screen

@InjectNavigationScreen
class SelectItemFromListScreen : Screen<SelectItemFromListScreenKey>() {
   @Composable
   override fun Content(key: SelectItemFromListScreenKey) {
      val activity = LocalContext.current.requireActivity().let { it as TaskerConfigurationActivity }

      val labels = rememberTextFieldState(activity.existingData.getString(BundleKeys.LIST_LABELS).orEmpty())
      val keys = rememberTextFieldState(activity.existingData.getString(BundleKeys.LIST_KEYS).orEmpty())

      fun save() {
         activity.saveConfiguration(
            Bundle().apply {
               putString(BundleKeys.ACTION, TaskerAction.SELECT_ITEM_FROM_LIST.name)
               putString(BundleKeys.LIST_LABELS, labels.text.toString())
               putString(BundleKeys.LIST_KEYS, keys.text.toString())
               putString(
                  TaskerPluginConstants.VARIABLE_REPLACE_KEYS,
                  listOf(
                     BundleKeys.LIST_LABELS,
                     BundleKeys.LIST_KEYS,
                  ).joinToString(" ")
               )
            },
            activity.getString(R.string.select_an_entry_from_the_list),
            arrayOf("${BundleKeys.VARIABLE_RESULT}\n${activity.getString(R.string.selected_key)}"),
         )
      }

      SelectItemFromListScreenContent(
         labels = labels,
         keys = keys,
      )
      Autosave(
         labels = labels,
         keys = keys,
         save = { save() },
      )
   }
}

@Composable
private fun SelectItemFromListScreenContent(
   labels: TextFieldState,
   keys: TextFieldState,
) {
   Column(
      Modifier
         .verticalScroll(rememberScrollState())
         .padding(8.dp)
         .safeDrawingPadding(),
      verticalArrangement = Arrangement.spacedBy(8.dp)
   ) {
      Text(stringResource(R.string.labels), style = MaterialTheme.typography.headlineSmall)
      Text(
         stringResource(R.string.labels_description),
         style = MaterialTheme.typography.bodySmall
      )
      TextField(
         labels,
         modifier = Modifier
            .fillMaxWidth()
            .padding(bottom = 16.dp),
         lineLimits = TextFieldLineLimits.MultiLine(),
      )

      Text(stringResource(R.string.keys), style = MaterialTheme.typography.headlineSmall)
      Text(
         stringResource(R.string.keys_description),
         style = MaterialTheme.typography.bodySmall
      )
      TextField(
         keys,
         modifier = Modifier
            .fillMaxWidth()
            .padding(bottom = 16.dp),
         lineLimits = TextFieldLineLimits.MultiLine(),
      )
   }
}

@Composable
private fun Autosave(
   labels: TextFieldState,
   keys: TextFieldState,
   save: () -> Unit,
) {
   // Use all texts to ensure they get recomposed here
   labels.text
   keys.text

   SideEffect {
      save()
   }
}

@FullScreenPreviews
@Composable
@ShowkaseComposable(group = "test")
internal fun SelectItemFromListScreenPreview() {
   PreviewTheme {
      SelectItemFromListScreenContent(
         rememberTextFieldState(),
         rememberTextFieldState(),
      )
   }
}

@Serializable
data object SelectItemFromListScreenKey : ScreenKey()
