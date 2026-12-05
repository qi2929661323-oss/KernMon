# 隠し機能

## .kernmonrc

デフォルトでは `/system/bin/sh` は `/system/etc/mkshrc` を読み込みます。

`/data/adb/kernmon/.kernmonrc` ファイルを作成することで、カスタマイズした rc ファイルを su に読み込ませられます。