#pragma once
#include "juego.h"

// Recupera la partida guardada, si existe
void cargarPartida();

// Se llama en cada vuelta del loop: guarda cada cierto tiempo y en momentos clave
void guardarSiHaceFalta();
