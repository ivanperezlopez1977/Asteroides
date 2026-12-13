<div align="center">

# ☄️ Asteroides

**Un juego de naves y asteroides escrito en C puro con [raylib](https://www.raylib.com/)**

![C](https://img.shields.io/badge/lenguaje-C-00599C?style=for-the-badge&logo=c&logoColor=white)
![raylib](https://img.shields.io/badge/raylib-5.x-black?style=for-the-badge)
![Windows](https://img.shields.io/badge/Windows-MSYS2-0078D6?style=for-the-badge&logo=windows&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-GCC-FCC624?style=for-the-badge&logo=linux&logoColor=black)
![Licencia](https://img.shields.io/badge/licencia-GPLv3-green?style=for-the-badge)

<table>
  <tr>
    <td align="center"><img src="docs/captura.png" alt="Partida en curso en el nivel 2, con la nave acelerando entre asteroides" width="270"><br><sub>🎮 Partida en curso</sub></td>
    <td align="center"><img src="docs/nivel.png" alt="Pantalla de nivel superado" width="270"><br><sub>⭐ Nivel superado</sub></td>
    <td align="center"><img src="docs/gameover.png" alt="Pantalla de Game Over con la nave estallando" width="270"><br><sub>💀 Game Over</sub></td>
  </tr>
</table>

</div>

---

## 📖 Índice

- [Sobre el proyecto](#-sobre-el-proyecto)
- [Cómo se juega](#️-cómo-se-juega)
- [Instalación en Windows (MSYS2)](#️-instalación-en-windows-msys2)
- [Instalación en Linux](#-instalación-en-linux)
- [Compilar y ejecutar](#-compilar-y-ejecutar)
- [Cómo funciona el código](#-cómo-funciona-el-código)
- [Hoja de ruta](#️-hoja-de-ruta)
- [Licencia](#-licencia)

---

## 🎮 Sobre el proyecto

Proyecto de aprendizaje en el que se construye, paso a paso, un juego de naves con **C** y la biblioteca gráfica **raylib**: pilotas una nave que gira y acelera con inercia en mitad de un campo de asteroides, y tienes que hacerlos pedazos antes de que te alcancen.

Es el tercer juego de la serie, después de [Arkanoid en C](https://github.com/ivanperezlopez1977/Arkanoid) y [Plaga Galáctica](https://github.com/ivanperezlopez1977/PlagaGalactica), y añade dos ideas nuevas:

- **Movimiento basado en el tiempo** (`dt`): las velocidades van en píxeles por segundo, no por fotograma.
- **Memoria dinámica**: los asteroides se guardan en un array que crece con `realloc`, como una `List<T>` de C#.

### ✨ Características

- 🚀 Nave que **gira**, **acelera** con inercia y frena poco a poco por rozamiento
- 🔥 Llama del motor que parpadea mientras aceleras
- 🌀 Todo **atraviesa los bordes**: lo que sale por un lado entra por el contrario
- 🔴 **Disparos** que heredan la velocidad de la nave y desaparecen al cabo de 1,5 segundos (hasta 8 a la vez)
- ☄️ **Asteroides** con forma irregular que giran sobre sí mismos
- 💔 Al acertar, los grandes se parten en **dos medianos**, los medianos en **dos pequeños**, y los pequeños desaparecen
- 💯 Los pequeños valen más: **20**, **50** y **100 puntos**
- 💥 **Explosiones de partículas** y sonido distinto según el tamaño de la roca
- 🛡️ Al perder una vida, la nave reaparece en el centro y **parpadea** invulnerable durante 2 segundos
- 🧱 **3 niveles**, con un asteroide más y más rápidos en cada uno
- ❤️ **3 vidas**
- 🔊 **Efectos de sonido** generados por código, sin archivos de audio
- 🌌 Fondo de **estrellas** en movimiento
- 🏆 Pantallas de **NIVEL SUPERADO**, **VICTORIA** y **GAME OVER**
- 🔁 **Volver a jugar** con <kbd>Enter</kbd> sin cerrar el juego

---

## 🕹️ Cómo se juega

| Tecla | Acción |
|:-----:|--------|
| <kbd>←</kbd> / <kbd>→</kbd> | Girar la nave |
| <kbd>↑</kbd> | Acelerar |
| <kbd>Espacio</kbd> | Disparar |
| <kbd>Enter</kbd> | Pasar al siguiente nivel o volver a jugar |
| <kbd>Esc</kbd> | Salir del juego |

**Objetivo:** limpia de asteroides los 3 niveles sin chocar más de 3 veces.

> [!TIP]
> La nave no se para al soltar <kbd>↑</kbd>: sigue deslizándose. Para frenar, gira hacia el lado contrario y acelera.

---

## 🛠️ Instalación en Windows (MSYS2)

En Windows usamos **[MSYS2](https://www.msys2.org/)**, que proporciona `gcc` y un gestor de paquetes (`pacman`) con el que se instala raylib en un solo comando.

### 1. Descargar e instalar MSYS2

1. Descarga el instalador desde **https://www.msys2.org/**.
2. Ejecútalo y acepta la ruta por defecto (`C:\msys64`) o elige otra (por ejemplo `D:\msys64`).
3. Al terminar, abre la terminal **MSYS2 UCRT64** desde el menú Inicio.

> [!IMPORTANT]
> Usa siempre la terminal **UCRT64** (icono dorado). Los paquetes de cada entorno (`ucrt64`, `mingw64`, `clang64`…) son independientes, y este proyecto está preparado para **UCRT64**.

### 2. Actualizar el sistema

```bash
pacman -Syu
```

Si la terminal se cierra sola durante la actualización, vuelve a abrirla y repite el comando hasta que diga que no hay nada que actualizar.

### 3. Instalar GCC, make y raylib

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-raylib make
```

Pulsa <kbd>Enter</kbd> para aceptar todos los paquetes del grupo `toolchain`. El grupo ya incluye `mingw32-make`, para usar desde PowerShell o CMD; el paquete `make` añade la orden `make` para la terminal UCRT64.

### 4. Comprobar la instalación

```bash
gcc --version
```

Deberías ver algo como `gcc.exe (Rev…, Built by MSYS2 project) …`.

### 5. (Opcional) Añadir el compilador al PATH de Windows

Para usar `gcc` desde **PowerShell**, **CMD** o **VS Code**, añade esta carpeta a la variable de entorno `Path` de tu usuario:

```
C:\msys64\ucrt64\bin
```

*(Ajústala si instalaste MSYS2 en otra unidad, por ejemplo `D:\msys64\ucrt64\bin`).*

Ruta: **Inicio → «Editar las variables de entorno del sistema» → Variables de entorno → Path → Editar → Nuevo**.

---

## 🐧 Instalación en Linux

En Linux solo hacen falta **GCC**, **make** y **raylib** (versión 5 o posterior). Muchas distribuciones ya traen raylib en sus repositorios.

### Opción A: desde el gestor de paquetes

| Distribución | Comando |
|--------------|---------|
| Debian 14+ / Ubuntu recientes | `sudo apt install build-essential libraylib-dev` |
| Fedora | `sudo dnf install gcc make raylib-devel` |
| Arch Linux / Manjaro | `sudo pacman -S gcc make raylib` |

> [!NOTE]
> En versiones antiguas de Debian y Ubuntu el paquete `libraylib-dev` no existe o es demasiado viejo. En ese caso, usa la opción B.

### Opción B: compilar raylib desde el código fuente

Sirve en cualquier distribución. Ejemplo para Debian / Ubuntu:

1. Instala las herramientas y las bibliotecas de sistema que necesita raylib (gráficos, ventanas y sonido):

   ```bash
   sudo apt install build-essential git cmake \
       libasound2-dev libx11-dev libxrandr-dev libxi-dev libxcursor-dev \
       libxinerama-dev libgl1-mesa-dev libglu1-mesa-dev \
       libwayland-dev libxkbcommon-dev
   ```

2. Descarga raylib, compílalo como biblioteca compartida e instálalo:

   ```bash
   git clone --depth 1 https://github.com/raysan5/raylib.git
   cd raylib
   cmake -B build -DBUILD_SHARED_LIBS=ON
   cmake --build build
   sudo cmake --install build
   sudo ldconfig
   ```

   `ldconfig` actualiza la lista de bibliotecas del sistema para que el juego encuentre `libraylib.so` al arrancar.

### Comprobar la instalación

```bash
gcc --version
```

---

## 🚀 Compilar y ejecutar

Clona el repositorio:

```bash
git clone https://github.com/ivanperezlopez1977/Asteroides.git
cd Asteroides
```

### Con make (recomendado)

El `Makefile` detecta si estás en Windows o en Linux y usa las opciones adecuadas:

| Orden | Qué hace |
|-------|----------|
| `make` | Compila el juego (solo si `main.c` ha cambiado) |
| `make run` | Compila si hace falta y ejecuta el juego |
| `make clean` | Borra el ejecutable |

> [!TIP]
> **Windows:** en la terminal UCRT64 usa `make`. Desde **PowerShell** o **CMD** la orden se llama `mingw32-make` (por ejemplo, `mingw32-make run`).

### A mano, en Windows (terminal UCRT64, PowerShell o CMD)

```bash
gcc -Wall -Wextra main.c -o asteroides.exe -lraylib -lopengl32 -lgdi32 -lwinmm
./asteroides.exe
```

### A mano, en Linux

```bash
gcc -Wall -Wextra main.c -o asteroides -lraylib -lm
./asteroides
```

| Opción | Para qué sirve |
|--------|----------------|
| `-Wall -Wextra` | Activa los avisos del compilador (muy recomendable al aprender) |
| `-o asteroides` | Nombre del ejecutable (en Linux no lleva `.exe`) |
| `-lraylib` | Enlaza la biblioteca raylib |
| `-lopengl32 -lgdi32 -lwinmm` | Solo Windows: bibliotecas del sistema que necesita raylib |
| `-lm` | Solo Linux: la biblioteca matemática (`sinf`, `cosf`, `sqrtf`…). En Windows va incluida |

> [!NOTE]
> **Windows:** el ejecutable enlaza raylib de forma dinámica, así que necesita `libraylib.dll` y `glfw3.dll`. Si lo lanzas desde la terminal UCRT64 o tienes `ucrt64\bin` en el `Path`, funciona directamente. Para llevarlo a otro PC, copia esas DLL junto al `.exe`.

> [!TIP]
> **Windows:** añade `-mwindows` al comando de compilación si no quieres que se abra una ventana de consola junto al juego.

> [!TIP]
> **Linux:** si `gcc` no encuentra raylib, prueba a pedirle las opciones a `pkg-config`:
>
> ```bash
> gcc -Wall -Wextra main.c -o asteroides $(pkg-config --cflags --libs raylib) -lm
> ```
>
> Y si al ejecutar aparece `error while loading shared libraries: libraylib.so`, ejecuta `sudo ldconfig`.

---

## 🧩 Cómo funciona el código

```
Asteroides/
├── main.c           # Todo el juego
├── Makefile         # Compilar con make
├── docs/            # Capturas para este README
├── LICENSE
└── README.md
```

### Tipos de datos

| Tipo | Qué guarda |
|------|------------|
| `Estado` | `JUGANDO`, `NIVEL_SUPERADO`, `GAME_OVER` o `VICTORIA` |
| `Nave` | Posición del centro, velocidad, ángulo y si está acelerando |
| `Bala` | Posición, velocidad y los segundos de `vida` que le quedan |
| `Estrella` | Posición y velocidad de una estrella del fondo |
| `Tamano` | `PEQUENO`, `MEDIANO` o `GRANDE` (valen 1, 2 y 3, y sirven para calcular el radio) |
| `Asteroide` | Posición, velocidad, tamaño, ángulo, velocidad de giro y la `forma` de sus vértices |
| `Particula` | Un trocito de explosión: posición, velocidad, color y segundos de vida |
| `Sonidos` | Los efectos de sonido del juego |
| `Partida` | Todo el estado de una partida, incluido el **array dinámico** de asteroides |

### Funciones

| Función | Qué hace |
|---------|----------|
| `rotar(...)` | Gira un vector alrededor del origen |
| `envolver(...)` | Hace que lo que sale por un borde entre por el contrario |
| `crearSonido(...)` / `crearRuido(...)` | Generan un pitido o el ruido de una explosión |
| `cargarSonidos()` / `descargarSonidos(...)` | Crean y liberan todos los efectos |
| `crearExplosion(...)` / `moverParticulas(...)` | Lanzan las partículas de una explosión y las mueven |
| `girarNave(...)` / `moverNave(...)` / `colocarNave(...)` | Controlan la nave y la devuelven al centro |
| `dispararBala(...)` / `moverBalas(...)` | Disparan y mueven las balas |
| `agregarAsteroide(...)` / `eliminarAsteroide(...)` | Añaden y quitan asteroides del array dinámico |
| `crearAsteroide(...)` / `crearAsteroideEnBorde(...)` | Crean un asteroide con forma y dirección al azar |
| `moverAsteroides(...)` | Mueve y gira los asteroides |
| `romperAsteroide(...)` | Hace explotar un asteroide y lo parte en dos más pequeños |
| `comprobarBalas(...)` | Bala contra asteroide: suma puntos y lo rompe |
| `comprobarNave(...)` | Nave contra asteroide: explosión, vida perdida e invulnerabilidad |
| `empezarNivel(...)` / `nuevaPartida(...)` | Preparan un nivel o una partida desde cero |
| `actualizarJuego(...)` | Toda la lógica de un fotograma mientras se juega |
| `dibujarJuego(...)` | Dibuja la pantalla completa |

### El bucle de juego

Cada vuelta del `while` es un fotograma:

```mermaid
flowchart LR
    A[Inicio] --> B{¿Cerrar ventana?}
    B -- No --> S[Estrellas y<br>partículas]
    S --> C{¿estado?}
    C -- JUGANDO --> D[Lógica<br>nave · balas · asteroides<br>choques]
    C -- otro --> G[¿ENTER?<br>siguiente nivel<br>o nueva partida]
    D --> E[Dibujo<br>estrellas · asteroides · nave<br>partículas · marcador · mensaje]
    G --> E
    E --> B
    B -- Sí --> F[Fin<br>free · descargar sonidos]
```

### Movimiento basado en el tiempo

`GetFrameTime()` devuelve los segundos que han pasado desde el fotograma anterior (`dt`, unos 0,0167 s a 60 FPS). Todas las velocidades van en **píxeles por segundo** y se multiplican por `dt`:

```c
n->pos.x += n->vel.x * dt;
```

Así el juego va igual de rápido aunque el ordenador no llegue a 60 FPS.

### La nave: girar, empujar y rozar

La nave guarda un ángulo, y su forma (un triángulo) se **gira** con `rotar` y se **traslada** a su posición antes de dibujarla. Al pulsar <kbd>↑</kbd> se suma a su velocidad un empujón en la dirección a la que apunta, y en cada fotograma pierde un poco de velocidad por **rozamiento**. Por eso tiene inercia: sigue avanzando aunque gire.

### Los asteroides: un array dinámico

A diferencia de las balas, que son un *pool* de tamaño fijo, no se sabe cuántos asteroides habrá: cada asteroide grande acaba partido en 6 trozos (2 medianos y 4 pequeños). Por eso se guardan en un array que **crece cuando hace falta**:

```c
if (p->numAsteroides == p->capacidad)
{
    int nuevaCap = (p->capacidad == 0) ? 8 : p->capacidad * 2;
    Asteroide *nuevo = realloc(p->asteroides, nuevaCap * sizeof(Asteroide));
    if (nuevo == NULL)
        return false;          /* sin memoria: el bloque viejo sigue siendo válido */
    p->asteroides = nuevo;
    p->capacidad  = nuevaCap;
}
```

- `numAsteroides` dice cuántos hay en uso y `capacidad` cuántos caben. Al llenarse, la capacidad se **duplica**.
- Para **quitar** uno, el último ocupa su hueco (`eliminarAsteroide`). Es instantáneo y aquí no importa el orden.
- Al empezar un nivel se pone `numAsteroides = 0` **sin liberar**: la memoria se reutiliza.
- Al salir del juego, un único `free(partida.asteroides)` devuelve toda la memoria.

> [!WARNING]
> Después de `eliminarAsteroide` o de `agregarAsteroide` (que puede llamar a `realloc` y **mover el array a otro sitio**), cualquier puntero a un asteroide deja de ser válido. Por eso `romperAsteroide` primero **copia** el asteroide que va a romper y trabaja con esa copia.

### Romper un asteroide

```mermaid
flowchart LR
    G[Grande<br>20 puntos] --> M1[Mediano<br>50 puntos]
    G --> M2[Mediano]
    M1 --> P1[Pequeño<br>100 puntos]
    M1 --> P2[Pequeño]
    P1 --> X[Desaparece]
```

Los trozos salen del mismo punto, en direcciones al azar y un 30 % más rápidos que el asteroide original.

### Formas irregulares

Cada asteroide es un polígono de 10 vértices. Al crearlo se guarda en `forma` cuánto sobresale cada vértice (entre el 75 % y el 120 % del radio); al dibujarlo se reparten los vértices alrededor del centro y se unen con líneas:

```c
float ang = a->angulo + k * 2.0f * PI / VERTICES_ASTEROIDE;
float r   = radio * a->forma[k];
v[k] = (Vector2){ a->pos.x + cosf(ang) * r, a->pos.y + sinf(ang) * r };
```

Para los choques se trata cada asteroide como un **círculo** (`CheckCollisionPointCircle` para las balas y `CheckCollisionCircles` para la nave): es mucho más sencillo y apenas se nota.

### Sonidos

No hay archivos `.wav`: el juego rellena arrays con las **muestras** del sonido (44 100 por segundo) y se las pasa a raylib con `LoadSoundFromWave`. Los disparos y las fanfarrias son ondas cuadradas cuyo tono sube o baja; las explosiones son **ruido aleatorio** que se vuelve más grave al final. Cuanto más grande es el asteroide, más larga y grave es su explosión.

### Parámetros ajustables

Las constantes al principio de `main.c` permiten cambiar el juego fácilmente:

| Constante | Valor | Descripción |
|-----------|:-----:|-------------|
| `ANCHO` × `ALTO` | 800 × 600 | Tamaño de la ventana |
| `GIRO_VEL` | 4 | Velocidad de giro de la nave (radianes por segundo) |
| `ACELERACION` | 300 | Empuje del motor (píxeles/segundo²) |
| `ROZAMIENTO` | 0,5 | Fracción de la velocidad que se pierde cada segundo |
| `RADIO_NAVE` | 10 | Radio de la nave para los choques |
| `INVULNERABLE` | 2 | Segundos de protección al reaparecer |
| `MAX_BALAS` | 8 | Balas que puede haber en pantalla a la vez |
| `BALA_VEL` | 500 | Velocidad de las balas (píxeles por segundo) |
| `BALA_VIDA` | 1,5 | Segundos que dura una bala |
| `ASTEROIDES_INICIALES` | 4 | Asteroides grandes del primer nivel (uno más en cada nivel) |
| `RADIO_POR_TAMANO` | 15 | Radio de un asteroide = tamaño × 15 (15, 30 y 45) |
| `VEL_MIN_ASTEROIDE` – `VEL_MAX_ASTEROIDE` | 40 – 100 | Velocidad de los asteroides nuevos |
| `VEL_POR_NIVEL` | 20 | Velocidad extra de los asteroides en cada nivel |
| `VEL_POR_DIVISION` | 1,3 | Cuánto más rápidos salen los trozos |
| `VERTICES_ASTEROIDE` | 10 | Lados del polígono de cada asteroide |
| `NUM_NIVELES` | 3 | Niveles de la partida |
| `VIDAS_INICIALES` | 3 | Vidas al empezar la partida |
| `MAX_PARTICULAS` | 400 | Partículas de explosión a la vez |

---

## 🗺️ Hoja de ruta

- [x] Ventana, bucle de juego y fondo de estrellas
- [x] Nave que gira y acelera con inercia
- [x] Atravesar los bordes de la pantalla
- [x] Balas con tiempo de vida
- [x] Asteroides en un array dinámico con `realloc`
- [x] Choques de balas y nave contra asteroides
- [x] Partir los asteroides en trozos más pequeños
- [x] Puntuación y vidas, con invulnerabilidad al reaparecer
- [x] Asteroides con forma irregular que giran
- [x] Explosiones de partículas
- [x] Sonidos y varios niveles
- [x] Pantallas de nivel superado, victoria y *game over*
- [x] Volver a jugar sin cerrar el juego (con <kbd>Enter</kbd>)
- [x] Capturas para este README

---

## 📜 Licencia

Distribuido bajo la licencia **GNU GPL v3**. Consulta el archivo [LICENSE](LICENSE) para más detalles.

<div align="center">

Hecho con ❤️ y C por **[ivanperezlopez1977](https://github.com/ivanperezlopez1977)**

</div>
