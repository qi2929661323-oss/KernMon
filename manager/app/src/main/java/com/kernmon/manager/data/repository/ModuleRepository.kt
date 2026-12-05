package com.kernmon.manager.data.repository

import com.kernmon.manager.data.model.Module
import com.kernmon.manager.data.model.ModuleUpdateInfo

interface ModuleRepository {
    suspend fun getModules(): Result<List<Module>>
    suspend fun checkUpdate(module: Module): Result<ModuleUpdateInfo>
}
