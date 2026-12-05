package com.kernmon.manager.ui.component.uninstalldialog

import androidx.compose.runtime.Composable
import com.kernmon.manager.ui.LocalUiMode
import com.kernmon.manager.ui.UiMode

@Composable
fun UninstallDialog(
    show: Boolean,
    onDismissRequest: () -> Unit
) {
    when (LocalUiMode.current) {
        UiMode.Miuix -> UninstallDialogMiuix(show, onDismissRequest)
        UiMode.Material -> UninstallDialogMaterial(show, onDismissRequest)
    }
}
