---
layout: home
title: Início

hero:
  name: KernMon
  text: Uma solução root baseada em kernel para Android
  tagline: ""
  image:
    src: /logo.png
    alt: KernMon
  actions:
    - theme: brand
      text: Iniciar
      link: /pt_BR/guide/what-is-kernmon
    - theme: alt
      text: Ver no GitHub
      link: https://github.com/your-org/KernMon

features:
  - title: Baseado em kernel
    details: Como o nome sugere, KernMon funciona no kernel Linux, dando-lhe mais controle sobre os apps do espaço do usuário.
  - title: Controle de acesso root
    details: Somente apps permitidos podem acessar ou ver su, todos os outros apps não estão cientes disso.
  - title: Privilégios root personalizáveis
    details: KernMon permite a personalização de su, uid, gid, grupos, capacidades e regras do SELinux, bloqueando privilégios root.
  - title: Sistema Metamodule
    details: Infraestrutura de módulos plugável permite modificações systemless em /system. Instale um metamodule como meta-overlayfs para habilitar a montagem de módulos.
