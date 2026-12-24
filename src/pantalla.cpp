#include "pantalla.h"
#include "minijuego.h"
#include "sprites/sprites.h"
#include "sonidos.h"
#include "fases.h"
#include <pgmspace.h>

static uint8_t frameActual = 0;
static int posX = 64; 
static int dirX = 2;
static bool necesidadRedibujarFondo = true;

// true solo en el primer dibujo de una pantalla: ahí se pinta todo, y después
// basta con repintar lo que cambia
static bool pantallaNueva = true;

// Buffer en RAM para hacer la copia de seguridad de la zona donde se moverá la mascota (hasta 64x64)
static uint16_t bufferFondoMascota[64 * 64]; 
static int posXAnterior = 64;
static int posYAnterior = 48;
static int tamanoAnterior = 56;
static bool primerRenderMascota = true;



// Color del fondo en un punto. Con la luz apagada se ve a la mitad de brillo.
static uint16_t colorFondo(int x, int y) {
  uint16_t color = pgm_read_word(&Background[y * 160 + x]);
  if (juego.luzApagada) color = (color >> 1) & 0x7BEF;
  return color;
}

// Repinta un trozo del fondo, fila a fila
static void dibujarZonaFondo(int x, int y, int w, int h) {
  uint16_t fila[160];
  if (x < 0) { w += x; x = 0; }
  if (x + w > 160) w = 160 - x;
  if (w <= 0) return;
  for (int j = y; j < y + h && j < 128; j++) {
    for (int i = 0; i < w; i++) fila[i] = colorFondo(x + i, j);
    tft.drawRGBBitmap(x, j, fila, w, 1);
  }
}

// 1. Guarda en la RAM los píxeles del fondo exactos donde se va a dibujar la mascota
static void guardarFondoBajoMascota(int16_t x, int16_t y, int16_t w, int16_t h) {
  tft.startWrite();
  for (int16_t j = 0; j < h; j++) {
    int16_t py = y + j;
    if (py < 0 || py >= 128) continue;

    for (int16_t i = 0; i < w; i++) {
      int16_t px = x + i;
      if (px < 0 || px >= 160) continue;

      // Lectura desde Flash a la RAM solo en el área reducida de la mascota
      bufferFondoMascota[j * w + i] = colorFondo(px, py);
    }
  }
  tft.endWrite();
}

// 2. Restaura desde la RAM la zona que fue pisada por la mascota en el frame anterior
static void restaurarFondoMascota() {
  if (primerRenderMascota) return; // Si es el primer frame, no hay nada que borrar

  // Dibuja directo desde la RAM (súper rápido)
  tft.drawRGBBitmap(posXAnterior, posYAnterior, bufferFondoMascota, tamanoAnterior, tamanoAnterior);
}

// Fuerza a que en el próximo frame se repinte el fondo y los iconos
void forzarRedibujadoPantalla() {
  necesidadRedibujarFondo = true;
}

static void dibujarSprite(const uint16_t* sprite, int x, int y, int w, int h) {
  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      uint16_t pixel = pgm_read_word(&sprite[j * w + i]);
      if (pixel != 0xFFFF) {
        tft.drawPixel(x + i, y + j, pixel);
      }
    }
  }
}

// Igual que dibujarSprite, pero pintando también el fondo liso. Al sustituir
// cada píxel una sola vez, no hace falta borrar antes y no parpadea.
static void dibujarSpriteOpaco(const uint16_t* sprite, int x, int y, int w, int h, uint16_t fondo) {
  uint16_t fila[64];
  for (int j = 0; j < h; j++) {
    for (int i = 0; i < w; i++) {
      uint16_t pixel = pgm_read_word(&sprite[j * w + i]);
      fila[i] = (pixel == 0xFFFF) ? fondo : pixel;
    }
    tft.drawRGBBitmap(x, y + j, fila, w, 1);
  }
}

static void dibujarFondo() {
  dibujarZonaFondo(0, 0, 160, 128);
}

static void obtenerSprite(const uint16_t** sprite, int* tamano) {
  bool usarSleep = juego.durmiendo && juego.luzApagada;
  bool usarIll   = juego.enferma;

  switch (juego.fase) {
    case FASE_BEBE:
      *tamano = 32;
      if (usarSleep)    *sprite = (frameActual == 0) ? Baby_Sleep1    : Baby_Sleep2;
      else if (usarIll) *sprite = (frameActual == 0) ? Baby_Ill0_Sheet  : Baby_Ill1_Sheet;
      else              *sprite = (frameActual == 0) ? Baby_Idle0       : Baby_Idle1;
      break;
    case FASE_TODDLER:
      *tamano = 32;
      if (usarSleep)    *sprite = (frameActual == 0) ? Toddler_Sleep0   : Toddler_Sleep1;
      else if (usarIll) *sprite = (frameActual == 0) ? Toddler_Ill0     : Toddler_Ill1;
      else              *sprite = (frameActual == 0) ? Toddler_Idle0    : Toddler_Idle1;
      break;
    case FASE_ADOLESCENTE:
      *tamano = 48;
      if (usarSleep)    *sprite = (frameActual == 0) ? Teenager_Sleep0  : Teenager_Sleep1;
      else if (usarIll) *sprite = (frameActual == 0) ? Teenager_Ill0    : Teenager_Ill1;
      else              *sprite = (frameActual == 0) ? Teenager_Idle0   : Teenager_Idle1;
      break;
    case FASE_ADULTO:
      *tamano = 64;
      if (usarSleep)    *sprite = (frameActual == 0) ? Adult_Sleep0     : Adult_Sleep1;
      else if (usarIll) *sprite = (frameActual == 0) ? Adult_Ill0       : Adult_Ill1;
      else              *sprite = (frameActual == 0) ? Adult_Idle0      : Adult_Idle1;
      break;
    case FASE_MALDITO:
      *tamano = 64;
      if (usarSleep)    *sprite = (frameActual == 0) ? Cursed_Sleep0    : Cursed_Sleep1;
      else if (usarIll) *sprite = (frameActual == 0) ? Cursed_Ill0      : Cursed_Ill1;
      else              *sprite = (frameActual == 0) ? Cursed_Idle0     : Cursed_Idle1;
      break;
    default:
      *tamano = 32;
      *sprite = Baby_Idle0;
      break;
  }
}

static void dibujarIconos() {
  if (juego.silenciado) {
    tft.setTextColor(COLOR_NEGRO);
    tft.setTextSize(1);
    tft.setCursor(130, 24);
    tft.print("MUDO");
  }

  const uint16_t* iconosArr[] = {
    Icon_Eat,
    juego.luzApagada ? Icon_LightOff : Icon_LightOn1,
    Icon_Play,
    Icon_Heal
  };

  for (int i = 0; i < 4; i++) {
    int x = i * 40 + 12;
    int y = 2;
    if (juego.iconoSeleccionado == i) {
      tft.drawRect(i * 40 + 2, 0, 36, 20, COLOR_NARANJA);
    }
    dibujarSprite(iconosArr[i], x, y, 16, 16);
  }

  const uint16_t* iconosAbj[] = {
    Icon_Clean,
    Icon_Stats,
    Icon_Discipline,
    Icon_Alarm
  };

  for (int i = 0; i < 4; i++) {
    int x = i * 40 + 12;
    int y = 110;

    if (i == 3) {
      if (hayProblema()) dibujarSprite(Icon_Alarm, x, y, 16, 16);
      continue;
    }

    if (juego.iconoSeleccionado == i + 4) {
      tft.drawRect(i * 40 + 2, 108, 36, 20, COLOR_NARANJA);
    }
    dibujarSprite(iconosAbj[i], x, y, 16, 16);
  }
}

static void dibujarMascota() {
  const uint16_t* spriteActual = nullptr;
  int tamano = 32;
  obtenerSprite(&spriteActual, &tamano);

  int y = 20 + (88 - tamano) / 2;

  // 1. GESTIÓN DEL FONDO
  if (necesidadRedibujarFondo) {
    dibujarFondo();
    dibujarIconos();
    necesidadRedibujarFondo = false;
    primerRenderMascota = true;
  } else {
    // Restauramos únicamente el área que tapaba la mascota antes desde la RAM
    restaurarFondoMascota();
  }

  // 2. MOVER LA MASCOTA (dormida se queda quieta)
  bool dormida = juego.durmiendo && juego.luzApagada;
  if (!dormida) posX += dirX;
  if (posX <= 2) {
    posX = 2;
    dirX = -dirX;
  } else if (posX >= (160 - tamano - 2)) {
    posX = 160 - tamano - 2;
    dirX = -dirX;
  }

  // 3. RESPALDO DEL FONDO DE LA NUEVA POSICIÓN
  guardarFondoBajoMascota(posX, y, tamano, tamano);

  // Guardamos las coordenadas para el siguiente frame
  posXAnterior = posX;
  posYAnterior = y;
  tamanoAnterior = tamano;
  primerRenderMascota = false;

  // 4. DIBUJAR MASCOTA Y TEXTOS/ALERTAS
  dibujarSprite(spriteActual, posX, y, tamano, tamano);

  if (juego.temperatura <= 2) {
    tft.setTextColor(COLOR_AZUL);
    tft.setTextSize(2);
    tft.setCursor(5, 24);
    tft.print("*");
  }

  if (dormida) {
    tft.setTextColor(COLOR_NEGRO);
    tft.setTextSize(1);
    int xText = (posX + tamano + 10 < 150) ? (posX + tamano + 2) : (posX - 20);
    dibujarZonaFondo(xText, y, 18, 8); // Borra las "z" anteriores
    tft.setCursor(xText, y);
    tft.print(frameActual == 0 ? "z" : "z z");
  }

  if (juego.sucia) {
    tft.setTextColor(COLOR_NARANJA);
    tft.setTextSize(1);
    tft.setCursor(5, 98);
    tft.print("~ sucia");
  }
  if (juego.enferma) {
    tft.setTextColor(COLOR_ROJO);
    tft.setTextSize(1);
    tft.setCursor(100, 98);
    tft.print("+ enferma");
  }
}

// FASE HUEVO

static void dibujarHuevo() {
  if (pantallaNueva) tft.fillScreen(COLOR_FONDO_HUEVO);

  int xRider = 48;
  int yRider = 30;

  if (frameActual == 0) {
    dibujarSpriteOpaco(Rider_Frame0, xRider, yRider, 64, 64, COLOR_FONDO_HUEVO);
  } else {
    dibujarSpriteOpaco(Rider_Frame1, xRider, yRider, 64, 64, COLOR_FONDO_HUEVO);
  }

  if (!juego.horaConfigurada) {
    tft.setTextColor(COLOR_NEGRO);
    tft.setTextSize(1);
    tft.setCursor(15, 105);
    tft.print("CENTRO: poner hora");
  }
}

static void dibujarSetearHora() {
  if (pantallaNueva) tft.fillScreen(COLOR_NEGRO);
  tft.setTextColor(COLOR_AMARILLO);
  tft.setTextSize(2);
  tft.setCursor(20, 20);
  tft.print("HORA:");
  tft.setTextColor(COLOR_BLANCO, COLOR_NEGRO); // Con fondo, para tapar la hora anterior
  tft.setCursor(20, 50);
  if (juego.hora < 10) tft.print("0");
  tft.print(juego.hora);
  tft.print(":");
  if (juego.minutos < 10) tft.print("0");
  tft.print(juego.minutos);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_GRIS);
  tft.setCursor(5, 100);
  tft.print("IZQ:hora CEN:min DER:OK");
}

static void dibujarComer() {
  const int NUM_PASOS = 6;

  const uint16_t* spriteActual = nullptr;
  int tamano = 32;
  obtenerSprite(&spriteActual, &tamano);

  // Mueble, patas y puerta
  tft.fillScreen(COLOR_FONDO_HUEVO);
  tft.fillRect(18, 112, 14, 5, COLOR_NEGRO);
  tft.fillRect(128, 112, 14, 5, COLOR_NEGRO);
  tft.fillRoundRect(6, 14, 148, 98, 6, COLOR_NEGRO);
  tft.fillRoundRect(8, 16, 144, 94, 5, COLOR_GRIS);
  tft.fillRect(14, 22, 96, 82, COLOR_NEGRO);

  // Panel de la derecha: reloj, botones y rueda
  tft.fillRect(116, 24, 32, 16, COLOR_NEGRO);
  for (int boton = 0; boton < 6; boton++) {
    tft.fillRect(117 + (boton % 3) * 11, 46 + (boton / 3) * 10, 8, 7, COLOR_NEGRO);
  }
  tft.fillCircle(132, 84, 11, COLOR_NEGRO);
  tft.fillCircle(132, 84, 8, COLOR_NARANJA);

  int xMascota = 62 - tamano / 2;
  int yMascota = 98 - tamano;

  for (int paso = 0; paso < NUM_PASOS; paso++) {
    // La luz de dentro parpadea y la pizza gira un poco en el plato
    tft.fillRect(17, 25, 90, 76, (paso % 2 == 0) ? COLOR_AMARILLO : COLOR_NARANJA);
    tft.fillRect(24, 98, 76, 2, COLOR_NEGRO);
    dibujarSprite(spriteActual, xMascota + ((paso % 2 == 0) ? -2 : 2), yMascota, tamano, tamano);

    // Cuenta atrás en el reloj
    tft.fillRect(116, 24, 32, 16, COLOR_NEGRO);
    tft.setTextColor(COLOR_VERDE);
    tft.setTextSize(1);
    tft.setCursor(120, 28);
    tft.print("0:0");
    tft.print((NUM_PASOS - paso + 1) / 2);
    delay(250);
  }
  sonarComer(); // El "ding" del final

  juego.temperatura    = 5;
  juego.diasSinCalor   = 0;
  juego.minutosConFrio = 0;
  juego.pantallaActual = PANTALLA_MASCOTA;
  forzarRedibujadoPantalla();
  tft.fillScreen(COLOR_NEGRO);
}

static void dibujarLuz() {
  tft.fillScreen(COLOR_NEGRO);
  tft.setTextSize(2);
  tft.setCursor(20, 50);
  if (juego.luzApagada) {
    tft.setTextColor(COLOR_GRIS);
    tft.print("LUZ: OFF");
  } else {
    tft.setTextColor(COLOR_AMARILLO);
    tft.print("LUZ:  ON");
  }
  tft.setTextSize(1);
  tft.setTextColor(COLOR_GRIS);
  tft.setCursor(20, 100);
  tft.print("DER: volver");
}

static void dibujarJugar() {
  // La partida se inicia en botones.cpp, al entrar desde el menú
  actualizarMinijuego();
}

static void dibujarCurar() {
  tft.fillScreen(COLOR_NEGRO);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_AZUL);
  tft.setCursor(20, 30);
  tft.print("CURAR");
  if (juego.enferma) {
    tft.setTextColor(COLOR_BLANCO);
    tft.setCursor(10, 60);
    tft.print("Mascota enferma.");
    tft.setCursor(10, 75);
    tft.print("CENTRO: curar");
  } else {
    tft.setTextColor(COLOR_VERDE);
    tft.setCursor(10, 60);
    tft.print("Esta sanita!");
  }
  tft.setTextColor(COLOR_GRIS);
  tft.setCursor(10, 110);
  tft.print("DER: volver");
}

static void dibujarLimpiar() {
  tft.fillScreen(COLOR_NEGRO);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_VERDE);
  tft.setCursor(20, 30);
  tft.print("LIMPIAR");
  if (juego.sucia) {
    tft.setTextColor(COLOR_BLANCO);
    tft.setCursor(10, 60);
    tft.print("Mascota sucia.");
    tft.setCursor(10, 75);
    tft.print("CENTRO: soplar");
  } else {
    tft.setTextColor(COLOR_VERDE);
    tft.setCursor(10, 60);
    tft.print("Esta limpita!");
  }
  tft.setTextColor(COLOR_GRIS);
  tft.setCursor(10, 110);
  tft.print("DER: volver");
}

void animarNegativa() {
  const uint16_t* spriteActual = nullptr;
  int tamano = 32;
  obtenerSprite(&spriteActual, &tamano);

  int xCentro  = (160 - tamano) / 2;
  int yMascota = 90 - tamano;

  tft.fillScreen(COLOR_FONDO_HUEVO);
  tft.setTextColor(COLOR_ROJO);
  tft.setTextSize(2);
  tft.setCursor(20, 102);
  tft.print("No quiero!");
  sonarMinijuegoPierde();

  for (int paso = 0; paso < 6; paso++) {
    int x = (paso % 2 == 0) ? xCentro - 6 : xCentro + 6;
    tft.fillRect(xCentro - 6, yMascota, tamano + 12, tamano, COLOR_FONDO_HUEVO);
    dibujarSprite(spriteActual, x, yMascota, tamano, tamano);
    delay(120);
  }
}

void animarSoplido() {
  const int NUM_SOPLIDOS = 3;
  const int NUM_PASOS    = 5;
  const int NUM_MOTAS    = 6;

  const uint16_t* spriteActual = nullptr;
  int tamano = 32;
  obtenerSprite(&spriteActual, &tamano);

  int xMascota = 82;
  int yMascota = (128 - tamano) / 2;

  tft.fillScreen(COLOR_FONDO_HUEVO);

  for (int soplido = 0; soplido < NUM_SOPLIDOS; soplido++) {
    for (int paso = 0; paso < NUM_PASOS; paso++) {
      // La ráfaga de aire avanza hacia la pizza
      tft.fillRect(0, 56, 80, 16, COLOR_FONDO_HUEVO);
      dibujarSprite(Icon_Blow, 8 + paso * 13, 56, 16, 16);

      // La pizza y sus motas de suciedad
      tft.fillRect(80, 30, 80, 68, COLOR_FONDO_HUEVO);
      dibujarSprite(spriteActual, xMascota, yMascota, tamano, tamano);
      for (int mota = 0; mota < NUM_MOTAS; mota++) {
        int turno = mota / 2; // Cada soplido se lleva dos motas
        if (turno < soplido) continue;
        int x = xMascota + 4 + (mota * 7) % (tamano - 8);
        int y = yMascota + 4 + (mota * 13) % (tamano - 8);
        if (turno == soplido) {
          x += paso * 16;
          y -= paso * 2;
        }
        if (x < 157) tft.fillCircle(x, y, 2, COLOR_NEGRO);
      }
      delay(60);
    }
    sonarLimpiar();
  }

  tft.fillScreen(COLOR_FONDO_HUEVO);
  dibujarSprite(spriteActual, xMascota, yMascota, tamano, tamano);
  tft.setTextColor(COLOR_NEGRO);
  tft.setTextSize(1);
  tft.setCursor(15, 60);
  tft.print("Limpita!");
  delay(700);
}

static void dibujarStats() {
  if (pantallaNueva) tft.fillScreen(COLOR_NEGRO);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_BLANCO, COLOR_NEGRO); // Con fondo, para tapar los valores anteriores
  tft.setCursor(5, 10);  tft.print("TEMP:     "); tft.print(juego.temperatura);
  tft.setCursor(5, 25);  tft.print("ENERGIA:  "); tft.print(juego.energia);
  tft.setCursor(5, 40);  tft.print("FELICIDAD:"); tft.print(juego.felicidad);
  tft.setCursor(5, 55);  tft.print("DESOB:    "); tft.print(juego.desobediencia);
  tft.setCursor(5, 70);  tft.print("SUCIA:    "); tft.print(juego.sucia   ? "SI" : "NO");
  tft.setCursor(5, 85);  tft.print("ENFERMA:  "); tft.print(juego.enferma ? "SI" : "NO");
  tft.setCursor(5, 100); tft.print("FASE:     "); tft.print(juego.fase);
  tft.setTextColor(COLOR_GRIS);
  tft.setCursor(5, 115); tft.print("CEN:hora  DER:volver");

  // Reloj y edad a la derecha
  tft.setTextColor(COLOR_AMARILLO, COLOR_NEGRO);
  tft.setCursor(100, 10);
  if (juego.hora < 10) tft.print("0");
  tft.print(juego.hora);
  tft.print(":");
  if (juego.minutos < 10) tft.print("0");
  tft.print(juego.minutos);
  tft.setCursor(100, 25);
  tft.print("Dia ");
  tft.print(juego.edadEnMinutos / 1440 + 1);
}

static void dibujarDisciplina() {
  tft.fillScreen(COLOR_NEGRO);
  tft.setTextSize(1);
  tft.setTextColor(COLOR_ROJO);
  tft.setCursor(10, 30);
  tft.print("DISCIPLINA");
  tft.setTextColor(COLOR_BLANCO);
  tft.setCursor(10, 55);
  tft.print("Desob: ");
  tft.print(juego.desobediencia);
  tft.print("/5");
  if (juego.minutosParaRenir > 0) {
    tft.setCursor(10, 70);
    tft.print("Se ha portado mal!");
    tft.setCursor(10, 85);
    tft.print("CENTRO: reprimenda");
  } else if (juego.desobediencia > 0) {
    tft.setCursor(10, 70);
    tft.print("Ahora se porta bien.");
    tft.setCursor(10, 85);
    tft.print("Si la rines, triste");
  } else {
    tft.setTextColor(COLOR_VERDE);
    tft.setCursor(10, 75);
    tft.print("Bien portada!");
  }
  tft.setTextColor(COLOR_GRIS);
  tft.setCursor(10, 110);
  tft.print("DER: volver");
}

static void dibujarEstadoAlterado() {
  tft.fillScreen(COLOR_NEGRO);
  tft.setTextColor(COLOR_ROJO);
  tft.setTextSize(1);
  tft.setCursor(5, 15);
  tft.print("ESTADO ALTERADO");
  tft.setTextColor(COLOR_BLANCO);
  int y = 35;
  if (juego.enferma)            { tft.setCursor(5, y); tft.print("! ENFERMA");            y += 15; }
  if (juego.sucia)              { tft.setCursor(5, y); tft.print("! SUCIA");              y += 15; }
  if (juego.desobediencia >= 4) { tft.setCursor(5, y); tft.print("! PELIGRO MALDICION"); y += 15; }
  if (juego.temperatura == 0)   { tft.setCursor(5, y); tft.print("! SIN TEMPERATURA");   y += 15; }
  if (juego.felicidad == 0)     { tft.setCursor(5, y); tft.print("! SIN FELICIDAD");      y += 15; }
  tft.setTextColor(COLOR_GRIS);
  tft.setCursor(5, 110);
  tft.print("DER: volver");
}

static void dibujarMuerte() {
  if (!juego.sonidoMuerteReproducido) {
    sonarMuerte();
    juego.sonidoMuerteReproducido = true;
  }

  if (pantallaNueva) tft.fillScreen(COLOR_FONDO_HUEVO);
  dibujarSpriteOpaco(frameActual == 0 ? Ghost_Frame0 : Ghost_Frame1, 20, 20, 32, 42, COLOR_FONDO_HUEVO);

  tft.setTextColor(COLOR_ROJO);
  tft.setTextSize(1);
  tft.setCursor(58, 25);
  tft.print("DESCANSA");
  tft.setCursor(58, 37);
  tft.print("EN PAZ");
  
  tft.setTextColor(COLOR_NEGRO);
  tft.setCursor(58, 52);
  tft.print("Murio: ");
  if (juego.hora < 10) tft.print("0");
  tft.print(juego.hora);
  tft.print(":");
  if (juego.minutos < 10) tft.print("0");
  tft.print(juego.minutos);

  tft.setCursor(58, 64);
  tft.print("Vivio ");
  tft.print(juego.edadEnMinutos / 1440);
  tft.print(" dias");
  if (haLlegadoALaVejez()) {
    tft.setCursor(20, 76);
    tft.print("Una vida muy sabrosa");
  }

  static bool barraVisible = false;
  if (barraVisible && !juego.botonesLateralesMuerte) {
    tft.fillRect(14, 90, 100, 6, COLOR_FONDO_HUEVO); // Han soltado los botones
    barraVisible = false;
  }
  if (juego.botonesLateralesMuerte && juego.tiempoBotonMuerte > 0) {
    barraVisible = true;
    unsigned long transcurrido = millis() - juego.tiempoBotonMuerte;
    int progreso = map(transcurrido, 0, SEGUNDOS_REINICIO * 1000, 0, 100);
    progreso = constrain(progreso, 0, 100);
    tft.fillRect(14, 90, progreso, 6, COLOR_ROJO);
    tft.drawRect(14, 90, 100, 6, COLOR_NEGRO);
  }

  tft.setTextColor(COLOR_NEGRO);
  tft.setTextSize(1);
  tft.setCursor(5, 105);
  tft.print("[manten laterales 10s]");
}

static void dibujarEvolucion() {
  sonarEvolucion();

  for (int p = 0; p < 3; p++) {
    tft.fillScreen(COLOR_NEGRO);
    delay(150);
    tft.fillScreen(COLOR_BLANCO);
    delay(150);
  }

  tft.fillScreen(COLOR_NEGRO);
  tft.setTextColor(COLOR_AMARILLO);
  tft.setTextSize(2);
  tft.setCursor(10, 10);
  tft.print("EVOLUCION!");
  tft.setTextSize(1);
  tft.setTextColor(COLOR_BLANCO);
  tft.setCursor(30, 35);
  tft.print("Fase ");
  tft.print(juego.fase);

  const uint16_t* spriteNuevo = nullptr;
  int tamanoFinal = 32;
  obtenerSprite(&spriteNuevo, &tamanoFinal);

  for (int tam = 80; tam >= tamanoFinal; tam -= 16) {
    tft.fillRect(0, 45, 160, 80, COLOR_NEGRO);
    int xi = (160 - tam) / 2;
    int yi = 45 + (80 - tam) / 2;
    tft.drawRect(xi, yi, tam, tam, COLOR_AMARILLO);
    delay(300);
  }

  tft.fillRect(0, 45, 160, 80, COLOR_NEGRO);
  int xf = (160 - tamanoFinal) / 2;
  int yf = 45 + (80 - tamanoFinal) / 2;
  dibujarSprite(spriteNuevo, xf, yf, tamanoFinal, tamanoFinal);
  delay(1500);

  juego.pantallaActual = PANTALLA_MASCOTA;
  forzarRedibujadoPantalla();
  tft.fillScreen(COLOR_NEGRO);
}

// Resume en un número los datos que salen en los menús. Si no cambia, no hay
// nada que volver a dibujar.
static uint32_t firmaDatos() {
  uint32_t firma = juego.hora;
  firma = firma * 60 + juego.minutos;
  firma = firma * 6  + juego.temperatura;
  firma = firma * 6  + juego.energia;
  firma = firma * 6  + juego.felicidad;
  firma = firma * 6  + juego.desobediencia;
  firma = firma * 6  + juego.fase;
  firma = firma * 2  + juego.sucia;
  firma = firma * 2  + juego.enferma;
  firma = firma * 2  + juego.luzApagada;
  firma = firma * 2  + (juego.minutosParaRenir > 0);
  return firma;
}

// Pantallas quietas: solo se repintan si cambia algún dato
static bool esMenu(uint8_t pantalla) {
  return pantalla == PANTALLA_SETEAR_HORA || pantalla == PANTALLA_LUZ ||
         pantalla == PANTALLA_CURAR       || pantalla == PANTALLA_LIMPIAR ||
         pantalla == PANTALLA_STATS       || pantalla == PANTALLA_DISCIPLINA ||
         pantalla == PANTALLA_ESTADO_ALTERADO;
}

void actualizarPantalla() {
  static uint8_t  ultimaPantalla = 255;
  static uint32_t ultimaFirma    = 0;
  static bool     ultimaHoraPuesta = false;

  frameActual = !frameActual;

  uint32_t firma = firmaDatos();
  pantallaNueva  = juego.pantallaActual != ultimaPantalla ||
                   juego.horaConfigurada != ultimaHoraPuesta;
  bool nadaNuevo = !pantallaNueva && firma == ultimaFirma;

  ultimaPantalla   = juego.pantallaActual;
  ultimaFirma      = firma;
  ultimaHoraPuesta = juego.horaConfigurada;

  if (esMenu(juego.pantallaActual) && nadaNuevo) return;

  switch (juego.pantallaActual) {
    case PANTALLA_ANIMACION_HUEVO:  dibujarHuevo();          break;
    case PANTALLA_SETEAR_HORA:      dibujarSetearHora();     break;
    case PANTALLA_MASCOTA:          dibujarMascota();        break;
    case PANTALLA_COMER:            dibujarComer();          break;
    case PANTALLA_LUZ:              dibujarLuz();            break;
    case PANTALLA_JUGAR:            dibujarJugar();          break;
    case PANTALLA_CURAR:            dibujarCurar();          break;
    case PANTALLA_LIMPIAR:          dibujarLimpiar();        break;
    case PANTALLA_STATS:            dibujarStats();          break;
    case PANTALLA_DISCIPLINA:       dibujarDisciplina();     break;
    case PANTALLA_ESTADO_ALTERADO:  dibujarEstadoAlterado(); break;
    case PANTALLA_MUERTE:           dibujarMuerte();         break;
    case PANTALLA_EVOLUCION:        dibujarEvolucion();      break;
  }
}
