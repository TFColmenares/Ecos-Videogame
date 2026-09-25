#pragma once

namespace ecos {

// Paso fijo de simulacion: 60 actualizaciones logicas por segundo.
// Todo lo que dependa de "cuanto tiempo paso" (movimiento, deteccion de
// sonido, temporizadores) debe usar este valor, nunca el deltaTime real
// del frame de render.
inline constexpr float kFixedTimeStep = 1.f / 60.f;

// Evita que un lag puntual (p. ej. al minimizar la ventana) intente
// "recuperar" cientos de pasos de golpe.
inline constexpr float kMaxFrameTime = 0.25f;

}  // namespace ecos