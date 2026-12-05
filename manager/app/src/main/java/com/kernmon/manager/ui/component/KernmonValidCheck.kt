package com.kernmon.manager.ui.component

import androidx.compose.runtime.Composable
import com.kernmon.manager.Natives

@Composable
fun KernmonIsValid(
    content: @Composable () -> Unit
) {
    val isManager = Natives.isManager
    val kernmonVersion = if (isManager) Natives.version else null

    if (kernmonVersion != null) {
        content()
    }
}
