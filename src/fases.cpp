#include "fases.h"
#include "pantalla.h"
#include "sonidos.h"

void iniciarJuego() {
  juego.pantallaActual          = PANTALLA_ANIMACION_HUEVO;
  juego.temperatura             = 5;
  juego.energia                 = 5;
  juego.felicidad               = 5;
  juego.desobediencia           = 0;
  juego.victorias               = 0;
  juego.enferma                 = false;
  juego.sucia                   = false;
  juego.maldita                 = false;
  juego.viva                    = true;
  juego.luzApagada              = false;
  juego.durmiendo               = false;
  juego.silenciado              = false;
  juego.hora                    = 12;
  juego.minutos                 = 0;
  juego.horaConfigurada         = false;
  juego.fase                    = FASE_HUEVO;
  juego.edadEnMinutos           = 0;
  juego.minutosEnFaseActual     = 0;
  juego.iconoSeleccionado       = 0;
  juego.minutosParaRenir        = 0;
  juego.minutosConFrio          = 0;
  juego.minutosSucia            = 0;
  juego.diasSinCalor            = 0;
  juego.diasSinLimpiar          = 0;
  juego.diasEnfermo             = 0;
  juego.diasSinFeliz            = 0;
  juego.sonidoMuerteReproducido = false;
  juego.tiempoBotonMuerte       = 0;
  juego.botonesLateralesMuerte  = false;
}

// Enferma por frío o suciedad prolongados, y antes si se juntan los dos
static void comprobarEnfermedad() {
  if (juego.enferma) return;

  if (juego.temperatura == 0) juego.minutosConFrio++; else juego.minutosConFrio = 0;
  if (juego.sucia)            juego.minutosSucia++;   else juego.minutosSucia   = 0;

  bool muchoFrio      = juego.minutosConFrio >= MINUTOS_ENFERMAR_UNA_CAUSA;
  bool muchaSuciedad  = juego.minutosSucia   >= MINUTOS_ENFERMAR_UNA_CAUSA;
  bool ambasALaVez    = juego.minutosConFrio >= MINUTOS_ENFERMAR_AMBAS &&
                        juego.minutosSucia   >= MINUTOS_ENFERMAR_AMBAS;

  if (muchoFrio || muchaSuciedad || ambasALaVez) juego.enferma = true;
}

bool haLlegadoALaVejez() {
  return juego.fase == FASE_ADULTO &&
         juego.minutosEnFaseActual >= (uint32_t)DIAS_VIDA_ADULTA * 24 * 60;
}

static void comprobarMuerte() {
  if (juego.diasSinCalor    >= DIAS_SIN_CALOR)    juego.viva = false;
  if (juego.diasSinLimpiar  >= DIAS_SIN_LIMPIAR)  juego.viva = false;
  if (juego.diasEnfermo     >= DIAS_ENFERMO)       juego.viva = false;
  if (juego.diasSinFeliz    >= DIAS_SIN_FELIZ)     juego.viva = false;

  // La maldita solo vive un día
  if (juego.fase == FASE_MALDITO &&
      juego.minutosEnFaseActual >= (uint32_t)DIAS_VIDA_MALDITA * 24 * 60) juego.viva = false;

  if (haLlegadoALaVejez()) juego.viva = false;

  if (!juego.viva) {
    juego.pantallaActual = PANTALLA_MUERTE;
  }
}

static void comprobarEvolucion() {
  if (juego.fase == FASE_HUEVO) return;
  if (juego.fase >= FASE_ADULTO && !juego.maldita) return;
  if (juego.fase == FASE_MALDITO) return;

  uint32_t minutosPorFase = (uint32_t)DIAS_BEBE * 24 * 60;

  if (juego.minutosEnFaseActual >= minutosPorFase) {
    juego.minutosEnFaseActual = 0;
    juego.fase++;

    if (juego.fase == FASE_ADULTO && juego.desobediencia >= 5) {
      juego.maldita = true;
      juego.fase    = FASE_MALDITO;
    }

    juego.pantallaActual = PANTALLA_EVOLUCION;
  }
}

static void actualizarReloj() {
  juego.minutos++;
  if (juego.minutos >= 60) {
    juego.minutos = 0;
    juego.hora    = (juego.hora + 1) % 24;
  }

  juego.durmiendo = (juego.hora >= HORA_DORMIR || juego.hora < HORA_DESPERTAR);
}

bool hayProblema() {
  return juego.enferma || juego.sucia || juego.desobediencia >= 4 ||
         juego.temperatura == 0 || juego.felicidad == 0 ||
         (juego.durmiendo && !juego.luzApagada); // Pide que apagues la luz
}

bool seNiega(uint8_t destino) {
  if (destino != PANTALLA_COMER && destino != PANTALLA_JUGAR) return false;
  if (destino == PANTALLA_COMER && juego.temperatura == 0) return false; // Helada, acepta siempre
  if (juego.durmiendo && juego.luzApagada) return false;
  return random(0, 100) < juego.desobediencia * NEGARSE_POR_PUNTO;
}

void tickJuego() {
  if (!juego.viva) return;
  if (!juego.horaConfigurada) return;

  bool problemaAntes  = hayProblema();
  bool durmiendoAntes = juego.durmiendo;

  actualizarReloj();

  if (juego.fase == FASE_HUEVO) {
    juego.minutosEnFaseActual++;
    if (juego.minutosEnFaseActual >= MINUTOS_NACER) {
      juego.fase                = FASE_BEBE;
      juego.minutosEnFaseActual = 0;
      juego.pantallaActual      = PANTALLA_EVOLUCION;
    }
    return;
  }

  juego.edadEnMinutos++;
  if (juego.minutosParaRenir > 0) juego.minutosParaRenir--;
  juego.minutosEnFaseActual++;

  // Temperatura baja siempre
  if(juego.edadEnMinutos % 30 == 0){
    if (juego.temperatura > 0) juego.temperatura--;
  }

  // Felicidad baja si no duerme
  if (!juego.durmiendo && (juego.edadEnMinutos % 45 == 0)) {
    if (juego.felicidad > 0) juego.felicidad--;
  }

  // Energía
  if (juego.durmiendo && juego.luzApagada) {
    if(juego.edadEnMinutos % 15 == 0){
      if (juego.energia < 5) juego.energia++;
    }
  } else if (!juego.durmiendo) {
    if(juego.edadEnMinutos % MINUTOS_BAJA_ENERGIA == 0){
      if (juego.energia > 0) juego.energia--;
    }
  }

  // Suciedad 
  if (juego.edadEnMinutos % 120 == 0) {
    if (!juego.sucia) juego.sucia = true;
  }

  comprobarEnfermedad();

  // Desobediencia
  if(juego.edadEnMinutos % 90 == 0){
    if (juego.sucia   && juego.desobediencia < 5) juego.desobediencia++;
    if (juego.enferma && juego.desobediencia < 5) juego.desobediencia++;
  }

  // Contadores diarios
  if (juego.edadEnMinutos % 1440 == 0) {
    if (juego.temperatura == 0) juego.diasSinCalor++;    else juego.diasSinCalor   = 0;
    if (juego.sucia)            juego.diasSinLimpiar++;  else juego.diasSinLimpiar = 0;
    if (juego.enferma)          juego.diasEnfermo++;     else juego.diasEnfermo    = 0;
    if (juego.felicidad == 0)   juego.diasSinFeliz++;    else juego.diasSinFeliz   = 0;
  }

  comprobarMuerte();
  if (!juego.viva) return; // Si ha muerto no evoluciona (taparía la pantalla de muerte)
  comprobarEvolucion();

  // Repintar para que el icono de alarma aparezca o desaparezca al momento
  if (hayProblema() != problemaAntes || juego.durmiendo != durmiendoAntes) {
    forzarRedibujadoPantalla();
  }
  // Suena al empezar un problema, o al despertar si surgió de noche
  if (hayProblema() && !juego.durmiendo && (!problemaAntes || durmiendoAntes)) sonarAlarma();
}
