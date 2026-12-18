#pragma once

namespace Luma::Utils::Limiter {

void SetFPS(float fps); // 0 disables the limiter
void SetTimerThreshold(float ms);
void SetTimerSpin(float ms);
float GetLateMs(); // just stats
void PrePresent();

}
