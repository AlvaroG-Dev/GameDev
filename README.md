# GameDev

Proyecto de juego en **Unreal Engine 5.6** con C++, basado en la plantilla Third Person
(incluye las variantes Combat, Platforming y SideScrolling).

Módulo principal: `GameDev_MatrixGame`. Usa Enhanced Input y tiene preparado el
Gameplay Ability System (módulos `GameplayAbilities`, `GameplayTags`, `GameplayTasks`
y el plugin `GameplayAbilities` activado).

## Requisitos

- Unreal Engine 5.6 (Epic Games Launcher)
- Visual Studio 2022 con la carga de trabajo **Desarrollo de juegos con C++**
- Git y [Git LFS](https://git-lfs.com/) (los assets binarios van por LFS)

## Clonar

```powershell
git lfs install
git clone https://github.com/AlvaroG-Dev/GameDev.git
```

## Abrir y compilar

1. Clic derecho en `GameDev_MatrixGame.uproject` → **Generate Visual Studio project files**.
2. Abre `GameDev_MatrixGame.sln`, elige la configuración **Development Editor | Win64**
   y compila (Ctrl+Mayús+B). También puedes abrir directamente el `.uproject`: el editor
   te ofrecerá compilar los módulos que falten.

Compilación desde la línea de comandos:

```powershell
& "C:\Program Files\Epic Games\UE_5.6\Engine\Build\BatchFiles\Build.bat" GameDev_MatrixGameEditor Win64 Development -Project="$PWD\GameDev_MatrixGame.uproject" -WaitMutex
```

## Estructura

- `Source/` — código C++
- `Content/` — assets (Git LFS)
- `Config/` — configuración del proyecto

`Binaries/`, `Intermediate/`, `Saved/` y `DerivedDataCache/` se generan al compilar y no se suben al repositorio.
