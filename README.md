<p align="center">
  <img src="logo.png" width="104" height="104" alt="Lupa de L9 Trigger Finder">
</p>

# L9 Trigger Finder

Localiza los triggers que afectan a un objeto sin recorrer todo el nivel. Selecciona el objeto en el editor de Geometry Dash, pulsa **Ctrl+Shift+F** y usa **Ir** para saltar a un resultado.

[Descargar para Windows](https://github.com/qishilugatito-lab/L9-Trigger-Finder/releases/download/v1.0.0/l9.trigger-finder.geode) · [Guía de uso](about.md) · [Informar de un problema](https://github.com/qishilugatito-lab/L9-Trigger-Finder/issues)

## Instalación

La versión 1.0.0 está preparada para **Windows x64**, Geometry Dash **2.2091** y Geode **6.1.0**. Requiere **Node IDs** (`geode.node-ids` 1.20.0 o posterior). La versión probada fue 1.25.1.

1. Instala Node IDs desde el catálogo de Geode si aún no lo tienes.
2. Cierra el juego y copia `l9.trigger-finder.geode` en la carpeta `geode/mods` de Geometry Dash. Deja el archivo sin descomprimir.
3. Inicia el juego y abre el editor. Busca la lupa junto a deshacer y rehacer. Puedes cambiar el atajo en los ajustes del mod.

## Dos búsquedas útiles

- **Un objeto se mueve sin que sepas por qué.** Selecciónalo y abre el panel. Pulsa **Filtro** hasta ver los triggers de movimiento. Usa **Ir** para inspeccionar uno de ellos.
- **Sospechas que un trigger apunta a un grupo vacío.** Elige **Grupo**, abre **IDs** y cambia **Mostrar** a **Sin objetos**. Pulsa **Ver** para localizar la referencia.

Busca también por ID individual (`5`), rango (`1-20`) o lista (`3,7`). Las búsquedas se hacen en el equipo y conservan los objetos del nivel.

## Límites conocidos

- El índice registra las referencias directas de Spawn, sin seguir cadenas de remapeo.
- Se omiten el canal de Rotate Gameplay y los campos Extra ID de Event. En Adv. Follow pueden aparecer referencias que el modo activo oculta.
- La interfaz se probó en formato 16:9. Si la barra de posición tapa la lupa, usa el atajo de teclado. La compatibilidad con otros mods de editor aún está por comprobar.

## Compilación

Prepara el [entorno de desarrollo de Geode](https://docs.geode-sdk.org/getting-started/) para Windows con el SDK 6.1.0, Geode CLI, CMake 3.29 o posterior y un compilador compatible con C++23. Con `GEODE_SDK` apuntando al SDK, ejecuta desde la raíz del repositorio

```sh
geode build
```

El paquete se genera en `build/l9.trigger-finder.geode`. CMake tiene activada la opción `DONT_INSTALL` para que la compilación deje intacta la instalación del juego.
