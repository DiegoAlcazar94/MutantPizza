#pragma once
#include <Arduino.h>
#include "juego.h"

// Inicializa el estado del juego desde cero
void iniciarJuego();

// Se llama cada minuto — baja stats, comprueba muertes, evoluciones
void tickJuego();

// Dice si la mascota necesita algo (enciende el icono de alarma)
bool hayProblema();

// Dice si la adulta ya ha vivido todos sus días
bool haLlegadoALaVejez();

// Decide al azar si se niega a comer o a jugar, según su desobediencia
bool seNiega(uint8_t destino);