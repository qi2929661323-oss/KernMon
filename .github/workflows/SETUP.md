# GitHub Actions 构建说明

## 一、先准备 keystore（只需一次）

在本地（手机上用 termux，或任何有 keytool 的机器）：

```bash
keytool -genkeypair -v \
  -keystore release.jks \
  -alias mykey \
  -keyalg RSA -keysize 2048 -validity 10000 \
  -storepass 你的密码 -keypass 你的密码 \
  -dname "CN=YourName, OU=Dev, O=YourOrg, L=City, ST=State, C=CN"
```

**这个 keystore 要永久保存。** 丢了就再也签不出同一个 App 了。

转成 base64：

```bash
base64 -w 0 release.jks > release.jks.b64
```

## 二、在 GitHub 仓库设置 5 个 Secrets

仓库 → Settings → Secrets and variables → Actions → New repository secret

| Secret 名 | 值 |
|---|---|
| `KEYSTORE_B64` | `release.jks.b64` 的全部内容（一行） |
| `KEYSTORE_PASS` | 上面 `-storepass` 的密码 |
| `KEY_ALIAS` | `mykey` |
| `KEY_PASS` | 上面 `-keypass` 的密码 |

⚠️ **别把 release.jks 提交进仓库**，只放在 Secrets 里。

## 三、触发构建

仓库 → Actions → **Build Root Manager** → Run workflow

填写四个参数：

| 参数 | 例子 | 说明 |
|---|---|---|
| `kmi` | `android12-5.10` | 从 `uname -r` 解析，见下 |
| `package_name` | `com.kernmon.root` | 你的 applicationId |
| `ddk_release` | `20260828` | 默认值一般不用改 |
| `disable_manager_check` | `false` | true = 改包名免重编 ko |

### KMI 怎么算

| `uname -r` | KMI |
|---|---|
| `5.10.236-android12-9-xxx` | `android12-5.10` |
| `5.15.104-android13-8-xxx` | `android13-5.15` |
| `6.1.57-android14-11-xxx` | `android14-6.1` |
| `6.6.30-android15-8-xxx` | `android15-6.6` |
| `6.12.x-android16-6-xxx` | `android16-6.12` |

## 四、构建产出

流水线跑完，Actions 页面底部有两个 artifact：

```
ko     → kernelsu.ko          （单独留一份备份）
apk    → app-release.apk      （装这个）
```

## 五、四个 job 在干什么

```
sign-params   从 keystore 导出 DER 证书
              → expected_size = 0x%04x 的长度
              → expected_hash = DER 的 sha256
                    ↓
build-ko      在 DDK 容器里 make
              → KSU_PACKAGE_NAME / KSU_EXPECTED_SIZE / KSU_EXPECTED_HASH
                    ↓
build-ksud    ko 按 <KMI>_kernelsu.ko 命名塞进 assets
              → cargo build --target aarch64-linux-android
              → libksud.so（ko 已内嵌）
                    ↓
build-apk     libksud.so 放进 jniLibs
              → gradle assembleRelease
              → 签名 → APK
```

## 六、常见失败

| 现象 | 原因 | 修 |
|---|---|---|
| `缺少 secret KEYSTORE_B64` | Secrets 没设 | 补上 |
| `Failed to get android12-5.10_kernelsu.ko from assets` | ko 没塞进 ksud assets | 检查 build-ksud 的 cp |
| `applicationId` 没改成功 | sed 没匹配 | 手动改 `build.gradle.kts` |
| APK 装上后「未安装 KernelSU」 | ko 里的包名/哈希和 APK 对不上 | 检查 `package_name` 参数是否和 applicationId 一致 |
| gradle OOM | Actions 只有 7G 内存 | 加 `org.gradle.jvmargs=-Xmx4g` |

## 七、私有仓库的额度

免费账户私有仓库：**2000 分钟/月**。

这条流水线跑一次约 **12~18 分钟**（DDK 镜像拉取占大头，有缓存后 8 分钟左右）。

→ 一个月能跑 **100 次以上**，够用。

公开仓库无限，但会公开你的源码。
