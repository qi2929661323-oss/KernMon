---
description: KernMon-এর কম পরিচিত কিছু ফিচার, যেমন /data/adb/kernmon/.kernmonrc থেকে su-এর জন্য কাস্টম shell rc ফাইল লোড করা।
---

# লুকানো ফিচার {#hidden-features}

## .kernmonrc {#kernmonrc}

ডিফল্টভাবে `/system/bin/sh` লোড করে `/system/etc/mkshrc`।

`/data/adb/kernmon/.kernmonrc` নামে একটি ফাইল তৈরি করে আপনি su-কে দিয়ে নিজের কাস্টম rc ফাইল লোড করাতে পারেন।
