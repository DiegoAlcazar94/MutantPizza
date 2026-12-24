#include "sonidos.h"

// El zumbador se maneja con una señal que vibra (PWM). Así suena tanto si es
// pasivo (necesita la vibración) como si es activo (pita solo al recibir corriente).
#define CANAL_BUZZER 0

// Notas en hercios: cuanto más alto el número, más agudo
#define NOTA_GRAVE   1000
#define NOTA_MEDIA   1500
#define NOTA_AGUDA   2000
#define NOTA_MUY_AGUDA 2700

void iniciarSonido() {
  ledcSetup(CANAL_BUZZER, NOTA_AGUDA, 10);
  ledcAttachPin(PIN_BUZZER, CANAL_BUZZER);
  ledcWriteTone(CANAL_BUZZER, 0); // En silencio
}

// Emite una nota de la duración indicada
static void emitirTono(unsigned int nota, unsigned long duracion) {
  if (juego.silenciado) return;
  ledcWriteTone(CANAL_BUZZER, nota);
  delay(duracion);
  ledcWriteTone(CANAL_BUZZER, 0);
}

// Pausa entre notas
static void pausa(unsigned long duracion) {
  delay(duracion);
}

void sonarNavegacion() {
  emitirTono(NOTA_AGUDA, 50);
}

void sonarAccion() {
  emitirTono(NOTA_MUY_AGUDA, 80);
}

void sonarComer() {
  if (juego.silenciado) return;
  emitirTono(NOTA_MEDIA, 100); pausa(50);
  emitirTono(NOTA_AGUDA, 100); pausa(50);
  emitirTono(NOTA_MUY_AGUDA, 200);
}

void sonarLimpiar() {
  if (juego.silenciado) return;
  emitirTono(NOTA_MUY_AGUDA, 60); pausa(40);
  emitirTono(NOTA_AGUDA, 60); pausa(40);
  emitirTono(NOTA_MUY_AGUDA, 60);
}

void sonarCurar() {
  if (juego.silenciado) return;
  emitirTono(NOTA_MEDIA, 100); pausa(50);
  emitirTono(NOTA_AGUDA, 100); pausa(50);
  emitirTono(NOTA_MUY_AGUDA, 300);
}

void sonarEvolucion() {
  if (juego.silenciado) return;
  for (int i = 0; i < 5; i++) {
    emitirTono(NOTA_AGUDA, 150);
    pausa(80);
  }
  emitirTono(NOTA_MUY_AGUDA, 400);
}

void sonarMuerte() {
  if (juego.silenciado) return;
  emitirTono(NOTA_AGUDA, 300); pausa(100);
  emitirTono(NOTA_MEDIA, 300); pausa(100);
  emitirTono(NOTA_GRAVE, 600);
}

void sonarAlarma() {
  if (juego.silenciado) return;
  emitirTono(NOTA_MUY_AGUDA, 100); pausa(100);
  emitirTono(NOTA_MUY_AGUDA, 100); pausa(100);
  emitirTono(NOTA_MUY_AGUDA, 100);
}

void sonarMinijuegoGana() {
  if (juego.silenciado) return;
  emitirTono(NOTA_MEDIA, 100); pausa(50);
  emitirTono(NOTA_AGUDA, 100); pausa(50);
  emitirTono(NOTA_AGUDA, 100); pausa(50);
  emitirTono(NOTA_MUY_AGUDA, 400);
}

void sonarMinijuegoPierde() {
  if (juego.silenciado) return;
  emitirTono(NOTA_MEDIA, 400); pausa(100);
  emitirTono(NOTA_GRAVE, 600);
}

// Melodía al encender: también sirve para comprobar que el zumbador funciona
void sonarInicio() {
  emitirTono(NOTA_MEDIA, 120); pausa(40);
  emitirTono(NOTA_AGUDA, 120); pausa(40);
  emitirTono(NOTA_MUY_AGUDA, 250);
}
