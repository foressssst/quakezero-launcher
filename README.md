# Quake Zero Launcher

Launcher oficial de [Quake Zero](https://github.com/foressssst/quakezero), desarrollado en C con SDL3. Se encarga de la instalación, actualización y ejecución del juego en Windows, Linux y macOS.

[English](#english)

## Descargas

El launcher se distribuye junto con Quake Zero. Descarga el instalador más reciente para tu plataforma desde la [página de releases](https://github.com/foressssst/quakezero/releases).

## Estructura del repositorio

| Ruta | Descripción |
|---|---|
| `code/launcher/` | Código fuente, traducciones y configuración de CMake. |
| `code/tools/` | Herramientas de empaquetado y pruebas de instalación y actualización. |
| `content/launcher/` | Recursos gráficos y archivos del launcher. |
| `misc/` | Icono de la aplicación. |
| `version.txt` | Versión de Quake Zero asociada al lanzamiento. |

## Compilación

Inicializa los submódulos y compila el launcher con CMake utilizando los comandos de [Building from source](#building-from-source).

Las versiones compiladas desde este repositorio no permiten instalar ni actualizar el juego ni el propio launcher. Para jugar, usa el launcher oficial que viene con Quake Zero.

## Contribuir

Los reportes de errores, las propuestas de mejoras y los pull requests son bienvenidos.

- Utiliza los [issues de Quake Zero](https://github.com/foressssst/quakezero/issues) para reportar errores o proponer mejoras.
- Sigue la [guía de contribución](https://github.com/foressssst/quakezero/blob/main/.github/CONTRIBUTING.md) del proyecto al enviar cambios.
- Para cambios de mayor alcance, comenta tu propuesta en [Discord](https://discord.gg/JKDWykm2Jy) antes de comenzar a trabajar.

## Créditos

Recursos gráficos del launcher por **geze**.

Los componentes de terceros y sus respectivas licencias se encuentran detallados en la sección [Credits](#credits).

## Licencia

El código fuente del launcher se distribuye bajo la [GNU General Public License v2](COPYING.txt). Los componentes y recursos de terceros conservan sus respectivas licencias.

Quake Zero es un proyecto independiente y no es un lanzamiento oficial de id Software ni de Bethesda.

---

## English

Official launcher for [Quake Zero](https://github.com/foressssst/quakezero), written in C using SDL3. Handles game installation, updates and launching on Windows, Linux and macOS.

### Download

The launcher is distributed alongside Quake Zero. Download the latest installer for your platform from the [releases page](https://github.com/foressssst/quakezero/releases).

### Repository structure

| Path | Description |
|---|---|
| `code/launcher/` | Launcher source code, translations and CMake configuration. |
| `code/tools/` | Packaging tools and installation and update tests. |
| `content/launcher/` | Launcher artwork and resources. |
| `misc/` | Application icon. |
| `version.txt` | Associated Quake Zero release version. |

### Building from source

Initialize the submodules and build the launcher using CMake:

```bash
git submodule update --init --recursive
cmake -S code/launcher -B build/launcher -DCMAKE_BUILD_TYPE=MinSizeRel
cmake --build build/launcher --target quakezero-launcher
```

Builds from this repository cannot install or update the game or the launcher itself. To play, use the official launcher included with Quake Zero.

### Contributing

Bug reports, feature suggestions and pull requests are welcome.

- Use the [Quake Zero issue tracker](https://github.com/foressssst/quakezero/issues) to report bugs or suggest improvements.
- Follow the project's [contribution guidelines](https://github.com/foressssst/quakezero/blob/main/.github/CONTRIBUTING.md) when submitting changes.
- For larger changes, discuss your proposal on [Discord](https://discord.gg/JKDWykm2Jy) before starting work.

### Credits

Launcher artwork by **geze**.

The launcher uses the following third-party components, distributed under their respective licenses:

| Component | License |
|---|---|
| SDL3 | zlib |
| zlib | zlib |
| libjpeg-turbo | BSD and IJG |
| stb_truetype | Public domain or MIT |
| Vulkan Headers | Apache 2.0 or MIT |
| Fonts | SIL Open Font License |
| Twemoji flags | CC BY 4.0 |

### License

The launcher source code is licensed under the [GNU General Public License v2](COPYING.txt). Third-party components and resources retain their respective licenses.

Quake Zero is an independent project and is not an official release by id Software or Bethesda.
