#include "botones.h"
#include "minijuego.h"
#include "sonidos.h"
#include "juego.h"
#include "fases.h"
#include "pantalla.h"

static int ultimoIzq = HIGH;
static int ultimoCen = HIGH;
static int ultimoDer = HIGH;
static unsigned long ultimoTiempo = 0;
const unsigned long TIEMPO_ESPERA = 150;

void iniciarBotones() {
  pinMode(PIN_IZQ, INPUT_PULLUP);
  pinMode(PIN_CEN, INPUT_PULLUP);
  pinMode(PIN_DER, INPUT_PULLUP);
}

void leerBotones() {
  unsigned long ahora = millis();
  if (ahora - ultimoTiempo < TIEMPO_ESPERA) return;

  int izq = digitalRead(PIN_IZQ);
  int cen = digitalRead(PIN_CEN);
  int der = digitalRead(PIN_DER);

  bool pulsadoIzq = (izq == LOW && ultimoIzq == HIGH);
  bool pulsadoCen = (cen == LOW && ultimoCen == HIGH);
  bool pulsadoDer = (der == LOW && ultimoDer == HIGH);

  // Reinicio en pantalla de muerte manteniendo botones laterales
  if (juego.pantallaActual == PANTALLA_MUERTE) {
    bool ambosLaterales = (izq == LOW && der == LOW);
    if (ambosLaterales) {
      if (!juego.botonesLateralesMuerte) {
        juego.botonesLateralesMuerte = true;
        juego.tiempoBotonMuerte      = ahora;
      } else if (ahora - juego.tiempoBotonMuerte >= (unsigned long)SEGUNDOS_REINICIO * 1000) {
        // Han pasado 10 segundos con botones pulsados — reiniciar
        juego.sonidoMuerteReproducido = false;
        juego.botonesLateralesMuerte  = false;
        iniciarJuego();
      }
    } else {
      juego.botonesLateralesMuerte = false;
      juego.tiempoBotonMuerte      = 0;
    }
    ultimoIzq = izq;
    ultimoCen = cen;
    ultimoDer = der;
    return;
  }

  // Silenciar con dos laterales a la vez. Nadie los pulsa en el mismo instante
  // exacto, así que al notar uno esperamos un momento por si llega el otro.
  if (pulsadoIzq || pulsadoDer) {
    delay(60);
    if (digitalRead(PIN_IZQ) == LOW && digitalRead(PIN_DER) == LOW) {
      juego.silenciado = !juego.silenciado;
      sonarAccion(); // Solo se oye si se acaba de activar el sonido
      forzarRedibujadoPantalla();
      ultimoTiempo = ahora;
      ultimoIzq = LOW;
      ultimoCen = cen;
      ultimoDer = LOW;
      return;
    }
  }

  switch (juego.pantallaActual) {

    case PANTALLA_ANIMACION_HUEVO:
      if (pulsadoCen) {
        juego.pantallaActual = PANTALLA_SETEAR_HORA;
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_SETEAR_HORA:
      if (pulsadoIzq) {
        juego.hora = (juego.hora + 1) % 24;
        sonarNavegacion(); 
        ultimoTiempo = ahora;
      }
      if (pulsadoCen) {
        juego.minutos = (juego.minutos + 1) % 60;
        sonarNavegacion();
        ultimoTiempo = ahora;
      }
      if (pulsadoDer) {
        // La cuenta para nacer solo empieza la primera vez que se guarda la hora
        if (!juego.horaConfigurada) juego.minutosEnFaseActual = 0;
        juego.horaConfigurada = true;
        juego.pantallaActual  = (juego.fase == FASE_HUEVO) ? PANTALLA_ANIMACION_HUEVO
                                                           : PANTALLA_MASCOTA;
        forzarRedibujadoPantalla();
        sonarAccion();    
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_MASCOTA:
      if (pulsadoIzq) {
        juego.iconoSeleccionado = (juego.iconoSeleccionado + 1) % 7;
        forzarRedibujadoPantalla(); // <-- LLAMADO DESPUÉS DE CAMBIAR EL ICONO
        sonarNavegacion();
        ultimoTiempo = ahora;
      }
      if (pulsadoCen) {
        sonarAccion();
        if (juego.iconoSeleccionado == 1) {
          juego.luzApagada = !juego.luzApagada;
          forzarRedibujadoPantalla();
        } else {
          uint8_t destinos[] = {
            PANTALLA_COMER, PANTALLA_LUZ, PANTALLA_JUGAR, PANTALLA_CURAR,
            PANTALLA_LIMPIAR, PANTALLA_STATS, PANTALLA_DISCIPLINA
          };
          uint8_t destino = destinos[juego.iconoSeleccionado];
          if (seNiega(destino)) {
            animarNegativa();
            juego.minutosParaRenir = MINUTOS_PARA_RENIR;
            forzarRedibujadoPantalla();
            ultimoTiempo = ahora;
            break;
          }
          juego.pantallaActual = destino;

          // Cada vez que se entra a jugar empieza una partida nueva
          if (juego.pantallaActual == PANTALLA_JUGAR) iniciarMinijuego();
        }
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_LUZ:
      if (pulsadoDer) {
        juego.pantallaActual = PANTALLA_MASCOTA;
        forzarRedibujadoPantalla();
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_CURAR:
      if (pulsadoCen) {
        if (juego.enferma) {
          juego.enferma     = false;
          juego.diasEnfermo = 0;
          // Al curarla vuelve a empezar la cuenta para enfermar
          juego.minutosConFrio = 0;
          juego.minutosSucia   = 0;
          sonarCurar();
        }
        ultimoTiempo = ahora;
      }
      if (pulsadoDer) {
        juego.pantallaActual = PANTALLA_MASCOTA;
        forzarRedibujadoPantalla();
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_LIMPIAR:
      if (pulsadoCen) {
        if (juego.sucia) {
          animarSoplido();
          juego.sucia          = false;
          juego.diasSinLimpiar = 0;
          juego.minutosSucia   = 0;
          juego.pantallaActual = PANTALLA_MASCOTA;
          forzarRedibujadoPantalla();
        }
        ultimoTiempo = ahora;
      }
      if (pulsadoDer) {
        juego.pantallaActual = PANTALLA_MASCOTA;
        forzarRedibujadoPantalla();
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_DISCIPLINA:
      if (pulsadoCen) {
        if (juego.minutosParaRenir > 0) {
          // Con motivo: aprende la lección
          juego.minutosParaRenir = 0;
          if (juego.desobediencia > 0) juego.desobediencia--;
          sonarAccion();
        } else if (juego.desobediencia > 0) {
          // Sin motivo: no sirve de nada y se pone triste
          if (juego.felicidad > 0) juego.felicidad--;
          sonarNavegacion();
        }
        ultimoTiempo = ahora;
      }
      if (pulsadoDer) {
        juego.pantallaActual = PANTALLA_MASCOTA;
        forzarRedibujadoPantalla();
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_STATS:
      if (pulsadoCen) {
        juego.pantallaActual = PANTALLA_SETEAR_HORA;
        ultimoTiempo = ahora;
        break;
      }
      // Sin break: el botón derecho vuelve atrás igual que en la siguiente
    case PANTALLA_ESTADO_ALTERADO:
      if (pulsadoDer) {
        juego.pantallaActual = PANTALLA_MASCOTA;
        forzarRedibujadoPantalla();
        ultimoTiempo = ahora;
      }
      break;

    case PANTALLA_JUGAR:
      if (minijuegoActivo) {
        if (pulsadoIzq) { botonMinijuegoIzq(); ultimoTiempo = ahora; }
        if (pulsadoCen) { botonMinijuegoCen(); ultimoTiempo = ahora; }
        if (pulsadoDer) { botonMinijuegoDer(); ultimoTiempo = ahora; }
      } else {
        if (pulsadoDer) {
          juego.pantallaActual = PANTALLA_MASCOTA;
          forzarRedibujadoPantalla();
          ultimoTiempo = ahora;
        }
      }
      break;
  }

  ultimoIzq = izq;
  ultimoCen = cen;
  ultimoDer = der;
}