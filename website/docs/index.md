---
layout: home
title: Home

hero:
  name: KernMon
  text: A kernel-based root solution for Android
  tagline: ""
  image:
    src: /logo.png
    alt: KernMon
  actions:
    - theme: brand
      text: Get started
      link: /guide/what-is-kernmon
    - theme: alt
      text: View on GitHub
      link: https://github.com/your-org/KernMon

features:
  - title: Kernel-based
    details: As the name suggests, KernMon runs inside the Linux kernel, giving it more control over userspace apps.
  - title: Root access control
    details: Only permitted apps can access or see su; all other apps remain unaware of it.
  - title: Customizable root privileges
    details: KernMon allows customization of su's uid, gid, groups, capabilities, and SELinux rules, hardening root privileges.
  - title: Metamodule system
    details: Pluggable module infrastructure allows systemless /system modifications. Install a metamodule like meta-overlayfs to enable module mounting.
