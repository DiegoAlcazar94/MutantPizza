# REVISION.md — Mutant Pizza (Tamagotchi con ESP32)

## Tu tarea
Revisa este proyecto y dame un **informe en lenguaje sencillo** (el dueño está en su primer año de programación y es su primer proyecto de hardware). No cambies ningún archivo sin preguntarme antes. Solo lee, compila y reporta.

## Qué es el proyecto
Un Tamagotchi hecho con una **ESP32 de 30 pines** y una **pantalla ST7735 de 1,8" (160x128, SPI)**. La mascota es una pizza mutante que vive en una alcantarilla, y la carcasa final será una caja de pizza impresa en 3D.
- Lenguaje: C++ con el framework Arduino, en PlatformIO.
- Librerías: Adafruit GFX y Adafruit ST7735.

## Hardware y pines (en `src/juego.h`)
| Elemento | Pin |
|---|---|
| Pantalla CS / RST / DC | 5 / 4 / 2 |
| Pantalla SCL / SDA | 18 / 23 (SPI por defecto) |
| Botón izquierdo | 27 |
| Botón central | 26 |
| Botón derecho | 25 |
| Zumbador | 32 |

Los botones usan `INPUT_PULLUP` (leen LOW al pulsar). Al zumbador se le puso `digitalWrite` suponiendo que es activo, pero **no se sabe con certeza si es activo o pasivo** y **no suena**. Es el problema abierto más importante.

## Estructura de archivos (`src/`)
- `main.cpp`: crea el estado y la pantalla, setup y loop.
- `juego.h`: pines, colores, constantes, pantallas y la struct `EstadoJuego`.
- `fases.cpp/.h`: lógica del tiempo, stats, muerte y evolución (`tickJuego`).
- `pantalla.cpp/.h`: todo el dibujo.
- `botones.cpp/.h`: lectura de botones y navegación.
- `minijuego.cpp/.h`: minijuego de 3 carriles.
- `sonidos.cpp/.h`: sonidos del zumbador.
- `sprites/`: arrays RGB565 en `PROGMEM`; `sprites.h` los incluye todos.

## Reglas del juego (cómo DEBERÍA funcionar)
**Fases de vida:** huevo, bebé, toddler, adolescente, adulto o maldito. Cada fase dura 5 días reales.

**Fase huevo:**
1. Se ve la animación de un repartidor en moto con setos pasando por detrás.
2. Con el botón central se pasa a poner la hora: izquierdo cambia la hora, central los minutos, derecho guarda y vuelve al huevo.
3. Sin hora guardada, el huevo se queda así para siempre.
4. A los 15 minutos de guardar la hora nace el bebé.

**Pantalla principal:**
- Se muestran los iconos siempre, 4 arriba y 3 abajo más el aviso de alerta, sobre el fondo de alcantarilla.
- Izquierdo: mueve la selección. Central: entra en la función. El derecho vuelve atrás desde dentro de una función.
- Dos botones laterales a la vez: silenciar o activar el sonido.

**Funciones (iconos):**
1. **Comer** = precalentar en el microondas (animación de 1,5 s, sube la temperatura al máximo).
2. **Luz**: enciende o apaga la luz. De noche (23:00 a 7:00) y con la luz apagada, la mascota duerme.
3. **Jugar**: minijuego de carriles.
4. **Curar**: cura si está enferma.
5. **Limpiar**: limpia si está sucia.
6. **Stats**: muestra los valores.
7. **Disciplina**: baja la desobediencia.
8. **Estado alterado**: solo es un aviso, no se puede seleccionar. Aparece cuando hay algún problema.

**Stats (0 a 5):** temperatura (sustituye al hambre, baja sola), energía, felicidad y desobediencia.

**Muerte:** sin calor 2 días, sin limpiar 5 días, enferma 3 días o sin felicidad 5 días. En la pantalla de muerte hay que mantener los dos botones laterales 10 segundos para reiniciar.

**Maldito:** si la desobediencia llega al máximo antes de ser adulto, la evolución final es la versión maldita, que debería morir al día siguiente.

**Minijuego:** caen ingredientes y ratas por 3 carriles, la mascota se mueve con los 3 botones, hay 3 vidas, y con 20 ingredientes se gana. La velocidad sube poco a poco. Si se gana 3 veces, la felicidad sube al máximo. Si se pierde, baja un 10 %.

## Qué quiero que hagas

### 1. Compilar
En PowerShell, desde la raíz del proyecto:
```
~/.platformio/penv/Scripts/platformio.exe run
```
(el comando `pio` no está en el PATH). Dime si compila y lista los avisos (warnings).

### 2. Revisión del código (sin ejecutar nada en la placa)
Comprueba cada punto y marca **OK / FALLA / NO IMPLEMENTADO**, con el archivo y la línea:
- [ ] Todo lo que el código usa está definido. Por ejemplo, `juego.pantallaAnterior` se usa en `pantalla.cpp`; ¿existe en la struct?
- [ ] ¿`juego.enferma` se pone en `true` en algún sitio? (Sospecho que **nunca**, y entonces Curar no sirve para nada.)
- [ ] ¿La desobediencia sube al perder el minijuego, al no limpiar o al no curar?
- [ ] ¿El minijuego se reinicia bien cada vez que se entra? Mira la variable estática de `dibujarJugar()` en `pantalla.cpp`: sospecho que solo se inicializa la primera vez.
- [ ] ¿Está implementado lo de "ganar 3 veces = felicidad al máximo"? ¿Y que el maldito muera al día siguiente?
- [ ] ¿La energía tiene alguna consecuencia, o solo sube y baja sin efecto?
- [ ] ¿El reloj solo avanza si `horaConfigurada` es true? ¿Cambia a dormir a las 23:00 y despierta a las 7:00?
- [ ] ¿Hay `delay()` largos que bloqueen los botones o la pantalla? (Comer, evolución, minijuego, sonidos.)
- [ ] ¿`main.cpp` sigue teniendo la prueba temporal del zumbador en `setup()`? ¿Hay código duplicado o constantes definidas dos veces (por ejemplo `COLOR_FONDO_HUEVO`)?
- [ ] Colores: ¿`COLOR_BLANCO` está en `0xFF33`? `dibujarSprite()` trata `0xFFFF` y `0xFFFE` como transparentes. ¿Ese cambio puede causar problemas?
- [ ] ¿Los sprites usan `uint16_t` y las medidas esperadas? Bebé 32x32, toddler 40x40, adolescente 48x48, adulto y maldito 56x56, rider 64x64, iconos 16x16, fantasma 32x42, fondo 32x32.
- [ ] Pantalla de muerte: ¿se redibuja entera cada 500 ms y parpadea? ¿La barra de progreso de 10 s funciona?
- [ ] Zumbador: ¿el código de `sonidos.cpp` es coherente con un zumbador activo? Dime cómo adaptarlo si fuera pasivo (tonos con `ledcWriteTone`).
- [ ] `MS_TICK` está en `10000UL` (modo prueba, 1 tick = 10 s). Debería ser `60000UL` para juego real. Dime cuánto dura en horas reales un día del juego con cada valor.

### 3. Pruebas manuales para que las haga yo en la placa
Prepárame una lista corta, paso a paso y con el resultado esperado, para comprobar: huevo, poner hora, nacimiento, navegación de iconos, cada función, luz de noche y de día, minijuego (ganar y perder), enfermar y curar, suciedad, evolución, muerte y reinicio, silenciar y el zumbador.

## Formato del informe (importante)
Escríbelo **en español, con palabras sencillas**, sin jerga. Si usas un término técnico, explícalo en una frase. Estructura:
1. **Resumen en 5 líneas**: ¿funciona el juego?, ¿qué falta?
2. **Semáforo**: 🟢 funciona / 🟡 funciona a medias / 🔴 no funciona o no está hecho, por cada función del juego.
3. **Errores encontrados**, ordenados de más a menos grave, cada uno con: qué pasa, dónde está (archivo y línea) y cómo se arreglaría.
4. **Cosas que faltan** respecto a las reglas de arriba.
5. **Datos del juego**: duración real de cada fase, cuánto tarda en bajar cada stat, y cuánto tarda en morir por cada causa, con `MS_TICK` en 10000 y en 60000.
6. **Antes de soldar**: lista de lo que debe quedar arreglado antes del montaje final.
7. **Mi lista de pruebas** (punto 3).
No inventes datos: si algo no se puede saber sin ejecutar el juego en la placa, dilo.