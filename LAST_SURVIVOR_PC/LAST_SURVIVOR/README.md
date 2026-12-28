# LAST SURVIVOR (fase 1)

## Estado
- Probado: lógica y render (`make test`, con g++).
- Sin probar: `src/main.cpp` (SDL2: ventana, mando, audio). En este entorno no había SDL2.
- No existe todavía: PKG ni versión verificada para PS4.
- Gráficos: 2.5D (bloques con relieve y sombra), generados por código. Sonidos: sintetizados en `main.cpp`.
  Por eso no hay carpetas de imágenes ni de audio. La configuración (armas, enemigos) está al inicio de `src/game.h`.

## Análisis PS4
- SDK oficial de Sony: no disponible para homebrew.
- Opción elegida: OpenOrbis PS4 Toolchain (libre) + clang/lld. Incluye un ejemplo SDL2 basado en un port para PS4.
  https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain
- No hay OpenGL "de PC" listo para usar; por eso el render es por software.

## Probar en PC (Linux)
    sudo apt install g++ libsdl2-dev
    make test
    make pc && ./last_survivor     # con DualShock 4 conectado

## Compilar para PS4 y generar el PKG (fase 2, pendiente de validar)
1. Instala clang y lld, descarga la última release de OpenOrbis y define `OO_PS4_TOOLCHAIN`.
2. Compila sin cambios el ejemplo SDL2 de `samples/`. Debe generar un PKG: así se valida tu entorno.
3. Copia ese proyecto y sustituye su código por `src/main.cpp` y `src/game.h`.
4. Cambia título y Title ID en su script de build y compila.
Es probable que haya que adaptar `main.cpp` (inicio de vídeo, mando y audio del port SDL).

## Instalar con GoldHEN
1. Copia el PKG a la raíz de un USB en exFAT.
2. Carga GoldHEN en la PS4.
3. Ajustes > Debug Settings > Game > Package Installer, elige el PKG e instala.
4. Prueba: menú, movimiento, apuntado, R2, OPTIONS, sonido y fluidez.

## Fases siguientes
2. Port a PS4 y primer PKG. 3. Modelos 3D, escenario con obstáculos, más animación. 4. Récord guardado y ajuste de rendimiento.

## Fase 2 (sustituye a "Compilar para PS4" de arriba)
Cambios: los zombis ya no aparecen junto al jugador; el récord se guarda al salir desde la pausa; semilla aleatoria;
pausa al desconectar el mando; pantalla completa escalada; mando nativo (scePad) en PS4.

**Sin compilar ni probar:** `main.cpp`, el .exe, el PKG, el DualShock 4 y el workflow.

### Compilar en la nube (también desde móvil)
1. Sube el contenido de esta carpeta a un repositorio de GitHub, incluida la carpeta oculta `.github`.
2. Pestaña Actions > build > Run workflow.
3. Descarga los artefactos `LastSurvivor-Windows` y `LastSurvivor-PS4`.

### Compilar en local
- Windows (MSYS2 MINGW64, con gcc, make y SDL2): `make windows`
- PS4 (Linux, clang, lld, OpenOrbis v0.5.4): `cd ps4 && make`

### Prueba del DualShock 4 en Windows (por USB)
El menú debe mostrar MANDO CONECTADO. Comprueba stick izquierdo, stick derecho, R2, OPTIONS, X y círculo.
Teclado: WASD, flechas, Espacio, Esc, Enter, Retroceso.

### SDL2 en PS4
Se usa el port incluido en OpenOrbis (`-lSDL2`), con superficie de ventana (render por software).
Riesgos por validar: vídeo y audio del port, rendimiento a 1080p y las herramientas .NET en el servidor.

## Fase 3: gráficos 3D
`src/gfx.h`: render 3D propio (triángulos, z-buffer, cámara en perspectiva) a 960x540 escalado a 1080p; HUD a 1080p.
Modelos low-poly y textura generados por código; sin bibliotecas nuevas. 8 obstáculos con colisión (las balas los atraviesan).
Rendimiento en PS4 sin medir.

## Remaster, fase A
Icono nuevo (`ps4/make_icon.py`), 5 zombis, personaje equipado, 6 armas, recarga animada, farolas con mapa de luz,
contenedores, árboles, señales y rasterizado más eficiente. Modelos generados por código en `gfx.h`.
Pendiente: modelos Blender/OBJ con esqueleto, texturas de paredes y vehículos, tipografía y menú nuevos,
opciones de efectos y render multihilo o GPU. Sin compilar ni medir en PS4.

## Remaster B (parte 1)
Creditos, monedas, tienda en la pausa (OPTIONS), mejoras permanentes, estadisticas, jefe cada 5 oleadas y guardado (src/meta.h).
Pendiente: objetivos, arsenal, personajes, ajustes, mas enemigos, iconos de tienda, tipografia nueva, graficos y optimizacion.

## Remaster B (parte 2)
Objetivos por oleada y arsenal (arma inicial comprable, guardada en lastsurvivor.sav.ars). El guardado anterior no cambia.

## Optimizacion
Suelo precalculado, descarte de objetos fuera de pantalla, menos calculos por vertice. TRIANGULO alterna CALIDAD (960x540) y RENDIMIENTO (640x360); contador de FPS abajo.

## Final upgrade, fase 1
Auditoria: circulo en la tienda ya no abandona (hay opcion ABANDONAR), CARGADOR no rellena durante la recarga, compra de armas mas segura, Game Over con espera.
Enemigos: rapidos que zigzaguean, blindados que protegen, especiales que escupen, explosivos y jefe con segunda fase.
Pendiente: mapas, armas nuevas, habilidades, personajes, sonido, interfaz, modos y equilibrio.

## Final upgrade, fase 2
Tres mapas (ciudad, base militar, laboratorio) con suelo, decorado, luz y obstaculos propios. Se eligen en la ultima opcion del menu (X cambia).

## Final upgrade, fase 3
Armas nuevas en el arsenal: ametralladora, lanzallamas, lanzagranadas y rayo electrico. Corregido: las balas no se dibujaban desde el paso a 3D.

## Final upgrade, fase 4
src/audio.h: musica de menu, combate y jefe, ambiente por mapa, voces de enemigos, armas, recarga, compra y desbloqueo. CUADRADO activa o quita la musica.

## Final upgrade, fase 5
4 personajes y arbol de 9 habilidades (3 ramas con bonificacion al completarlas), guardados en lastsurvivor.sav.hero.

## Final upgrade, fase 6
Modo infinito o de 10 oleadas (con victoria), 3 dificultades, eventos aleatorios y 8 logros (lastsurvivor.sav.ach).

## Final upgrade, fase 7
Iconos en menus y tiendas; mapa, modo, dificultad, musica y calidad se guardan en lastsurvivor.sav.cfg.

## Final upgrade, fase 8 (equilibrio)
Los enemigos rapidos ya no superan la velocidad del jugador; plasma menos fuerte; rayo algo mas fuerte. El renderizado queda para el final.

## Final upgrade, fase 9
Municion especial en la tienda, 3 niveles de mejora por arma (X sobre el arma equipada) y desafios encadenados con premio (lastsurvivor.sav.ext).

## Final upgrade, fase 10 (renderizado)
Sombreado suave por vertice en modo calidad y piernas con rodilla. Sin GPU: sigue el render por software.

## Multijugador local
Hasta 4 mandos. Cada mando debe iniciar sesion con un usuario (boton PS). Sin probar en PS4.
El icono es la imagen original (ps4/icon_original.png). No ejecutar make_icon.py, lo sobrescribiria.

## Version PC con multijugador (src/main_pc.cpp + src/net.h)
El juego base (game.h, gfx.h, audio.h, meta.h) y la version PS4 (main.cpp) no cambian.

### Obtener el .exe
- Nube: sube la carpeta a GitHub (incluida `.github`), Actions > build > Run workflow, descarga `LastSurvivor-Windows`.
- Local (MSYS2 MINGW64 con gcc, make y SDL2): `make windows`

### Controles
WASD mover, raton apuntar y clic disparar (o flechas y Espacio), Esc pausa/tienda, Enter elegir, Retroceso volver,
M musica, Q calidad, F11 ventana o pantalla completa. Los mandos tambien funcionan.

### Jugar juntos (hasta 4)
- Mismo PC: con teclado+raton como J1, pulsa F2 para que los mandos sean J2, J3 y J4.
- En red: el anfitrion pulsa F5 y comparte su IP. Los demas pulsan F6, escriben la IP y Enter.
  Puerto TCP 47777. Permite el juego en el firewall de Windows. Por internet: ZeroTier, Tailscale o abrir el puerto.
- El anfitrion maneja menus, pausa y tienda; el progreso se guarda en su PC. Todos deben usar la misma version.
