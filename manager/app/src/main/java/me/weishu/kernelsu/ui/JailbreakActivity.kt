package me.weishu.kernelsu.ui

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.viewModels
import androidx.lifecycle.viewmodel.initializer
import androidx.lifecycle.viewmodel.viewModelFactory
import com.ghostlock.app.data.AndroidGhostlockRepository
import com.ghostlock.app.ui.GhostlockViewModel
import com.GhostKey.app.viewmodel.ExploitViewModel
import roro.stellar.manager.ui.features.workbench.PrivilegeWorkbenchScreen
import roro.stellar.manager.ui.theme.StellarTheme

/**
 * KernMon 提权工作台。
 *
 * 六个模式全部在这里选择：Stellar / DirtyFrag VR / GhostLock /
 * GhostKey / vivo 有线 / UHIDRoot。
 *
 * 管理器包名和 ksud 路径固定指向自己，不需要用户选择。
 */
class JailbreakActivity : ComponentActivity() {

    private var ghostlockRepository: AndroidGhostlockRepository? = null

    private val ghostlockViewModel by viewModels<GhostlockViewModel> {
        viewModelFactory {
            initializer {
                val self = this@JailbreakActivity
                val repository = AndroidGhostlockRepository(
                    self.applicationContext,
                    launchManagerPackage = self.packageName,
                    launchKsudPath = "${self.applicationInfo.nativeLibraryDir}/libksud.so",
                )
                ghostlockRepository = repository
                GhostlockViewModel(repository)
            }
        }
    }

    private val ghostKeyViewModel by viewModels<ExploitViewModel>()

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContent {
            StellarTheme {
                PrivilegeWorkbenchScreen(
                    ghostlockViewModel = ghostlockViewModel,
                    ghostKeyViewModel = ghostKeyViewModel,
                    onManagerTargetChanged = { pkg, ksud ->
                        ghostlockRepository?.updateAssistantManagerTarget(pkg, ksud)
                    },
                    onGhostlockEffect = { },
                )
            }
        }
    }
}
