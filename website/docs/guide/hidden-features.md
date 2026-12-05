---
description: Lesser-known KernMon features, such as loading a custom shell rc file for su from /data/adb/kernmon/.kernmonrc.
---

# Hidden features

## .kernmonrc

By default, `/system/bin/sh` loads `/system/etc/mkshrc`.

You can make su load customized rc file by creating a `/data/adb/kernmon/.kernmonrc` file.
