#include "guardado.h"
#include <Preferences.h>

// Si cambias la struct EstadoJuego, suma 1 a esta versión: así se descartan las
// partidas antiguas, que ya no encajarían.
#define VERSION_GUARDADO 2

// No conviene guardar sin parar, porque la memoria flash se desgasta
#define MS_ENTRE_GUARDADOS (5UL * 60UL * 1000UL)

static Preferences memoria;
static unsigned long ultimoGuardado = 0;

// Lo que había la última vez que se guardó, para detectar momentos clave
static uint8_t faseGuardada;
static bool    vivaGuardada;
static bool    horaGuardada;

static void recordarEstado() {
  faseGuardada   = juego.fase;
  vivaGuardada   = juego.viva;
  horaGuardada   = juego.horaConfigurada;
  ultimoGuardado = millis();
}

void cargarPartida() {
  EstadoJuego leida;

  memoria.begin("pizza", false);
  bool valida = memoria.getUChar("version", 0) == VERSION_GUARDADO &&
                memoria.getBytesLength("estado") == sizeof(leida) &&
                memoria.getBytes("estado", &leida, sizeof(leida)) == sizeof(leida);

  if (valida && leida.horaConfigurada) {
    juego = leida;
    juego.botonesLateralesMuerte = false;
    juego.tiempoBotonMuerte      = 0;

    // Apagada no cuenta el tiempo, así que hay que volver a poner la hora
    juego.pantallaActual = juego.viva ? PANTALLA_SETEAR_HORA : PANTALLA_MUERTE;
  }
  recordarEstado();
}

void guardarSiHaceFalta() {
  bool momentoClave = juego.fase != faseGuardada || juego.viva != vivaGuardada ||
                      juego.horaConfigurada != horaGuardada;
  bool tocaGuardar  = juego.horaConfigurada && juego.viva &&
                      millis() - ultimoGuardado >= MS_ENTRE_GUARDADOS;
  if (!momentoClave && !tocaGuardar) return;

  memoria.putBytes("estado", &juego, sizeof(juego));
  memoria.putUChar("version", VERSION_GUARDADO);
  recordarEstado();
}
