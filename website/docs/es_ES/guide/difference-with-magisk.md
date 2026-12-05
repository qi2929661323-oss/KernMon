---
description: Similitudes y diferencias entre los módulos de KernMon y los de Magisk, incluyendo el formato de módulo compartido, los scripts de arranque y el comportamiento específico de KernMon.
---

# Diferencias con Magisk {#difference-with-magisk}

Aunque los módulos de KernMon y de Magisk tienen muchas similitudes, es inevitable que existan algunas diferencias debido a que sus mecanismos de implementación son completamente distintos. Para que un módulo funcione tanto en Magisk como en KernMon, es fundamental comprender estas diferencias.

## Similitudes {#similarities}

- Formato de archivo del módulo: ambos usan el formato ZIP para organizar los módulos, y el formato del módulo es prácticamente el mismo.
- Directorio de instalación de los módulos: en ambos casos se encuentra en `/data/adb/modules`.
- Systemless: ambos permiten modificar `/system` de forma systemless mediante módulos.
- post-fs-data.sh: el momento de ejecución y la semántica son exactamente los mismos.
- service.sh: el momento de ejecución y la semántica son exactamente los mismos.
- system.prop: completamente igual.
- sepolicy.rule: completamente igual.
- BusyBox: en ambos casos los scripts se ejecutan en BusyBox con el "Standalone Mode" (modo autónomo) activado.

## Diferencias {#differences}

Antes de conocer las diferencias, es importante saber cómo identificar si un módulo se está ejecutando en KernMon o en Magisk. Para distinguirlo se puede usar la variable de entorno `KERNMON` en todos los lugares donde se ejecutan scripts del módulo (`customize.sh`, `post-fs-data.sh`, `service.sh`). En KernMon, esta variable de entorno tiene el valor `true`.

Estas son algunas de las diferencias:

- Los módulos de KernMon no pueden instalarse en modo Recovery.
- Los módulos de KernMon no tienen soporte integrado para Zygisk, pero se pueden usar módulos de Zygisk mediante [ZygiskNext](https://github.com/Dr-TSNG/ZygiskNext).
- **Arquitectura de montaje de módulos**: KernMon usa un [sistema de metamódulos](metamodule.md) en el que el montaje se delega a metamódulos intercambiables (p. ej., `meta-overlayfs`), mientras que Magisk tiene el montaje integrado en su núcleo. KernMon requiere instalar un metamódulo para habilitar el montaje de módulos.
- El método para reemplazar o eliminar archivos en los módulos de KernMon es completamente diferente al de Magisk. KernMon no admite el método `.replace`. En su lugar, para eliminar un archivo hay que crear un archivo con el mismo nombre mediante `mknod filename c 0 0`.
- Los directorios de BusyBox son diferentes. El BusyBox integrado en KernMon se encuentra en `/data/adb/kernmon/bin/busybox`, mientras que en Magisk está en `/data/adb/magisk/busybox`. **Hay que tener en cuenta que este es un comportamiento interno de KernMon y puede cambiar en el futuro.**
- KernMon no admite archivos `.replace`, pero sí admite las variables `REMOVE` y `REPLACE` para eliminar o reemplazar archivos y carpetas.
- KernMon añade la etapa `boot-completed` para ejecutar scripts una vez finalizado el proceso de arranque.
- KernMon añade la etapa `post-mount` para ejecutar scripts una vez completado el montaje de los módulos.
