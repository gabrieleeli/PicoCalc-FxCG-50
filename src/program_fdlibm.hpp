#pragma once
// fdlibm 5.3 (Sun Microsystems), le stesse funzioni di java.lang.StrictMath:
// risultati identici su ogni piattaforma (PC e PicoCalc) e uguali al JDK per
// Math.cbrt, Math.pow, Math.log e Random.nextGaussian (v1.21.0, QJ28).
namespace fx::prog::fdlibm {
double log(double x);
double pow(double x, double y);
double cbrt(double x);
} // namespace fx::prog::fdlibm
