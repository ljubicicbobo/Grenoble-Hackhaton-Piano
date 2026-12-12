/* flux_mems.h - Flux d'échantillons simulés, pour essayer les exemples (make exemples).
 * FLUX_BAGUETTE : 104 Hz, accéléromètre et gyroscope, des gestes de durées et d'amplitudes variées, des
 *   pauses parfois trop courtes pour réarmer, du bruit, une baguette parfois inclinée.
 * FLUX_TABLE : 1667 Hz, accéléromètre seul, la carte sous une table (gravité vers le bas, légèrement
 *   inclinée, qui dérive lentement), des tapes (oscillations amorties), des doubles tapes, des
 *   « FIFO pleine » (échantillons perdus) au hasard.
 * Le pilote imite app.c : après chaque signal, les échantillons de l'envoi sur l'UART sont perdus
 * (FLUX_PERTE_ENVOI), et perdu() est appelé. À inclure après la définition du type d'échantillon S. */
#include <math.h>
#include <stdlib.h>

static unsigned flux_rng = 2024u;
static int flux_rand(int n) { flux_rng = flux_rng * 1103515245u + 12345u; return (int)((flux_rng >> 16) % (unsigned)n); }

static void flux_jouer(int (*pousser)(const S *), void (*perdu)(void))
{
    S s;
    int skip = 0;
#ifdef FLUX_TABLE
    const int perte = 500;                                    /* ~0,3 s d'envoi à 1667 Hz */
    for (int ev = 0; ev < 260; ev++) {
        int repos = 50 + flux_rand(900);                     /* parfois trop court pour réarmer */
        int dbl = flux_rand(6) == 0;
        int n = repos + 300 + (dbl ? 120 : 0);
        float amp = 150.0f + (float)flux_rand(1500), f = 0.05f + 0.01f * (float)flux_rand(20);
        float px = (float)flux_rand(628) / 100.0f, py = (float)flux_rand(628) / 100.0f;
        for (int k = 0; k < n; k++) {
            float t = (float)(k - repos), v = 0.0f;
            if (t >= 0.0f) v = amp * expf(-t / 40.0f) * sinf(f * t);
            if (dbl && t >= 120.0f) v += 0.7f * amp * expf(-(t - 120.0f) / 40.0f) * sinf(f * (t - 120.0f));
            float drift = 20.0f * sinf((float)(ev * 1000 + k) / 20000.0f);
            s.ax = (int32_t)(30.0f + drift + v * cosf(px)) + flux_rand(13) - 6;
            s.ay = (int32_t)(-15.0f + v * sinf(py) * 0.6f) + flux_rand(13) - 6;
            s.az = (int32_t)(-1000.0f + v) + flux_rand(13) - 6;
            FLUX_GYRO_ZERO(s);
            if (flux_rand(3000) == 0) { perdu(); }           /* FIFO pleine */
            if (skip > 0) { skip--; continue; }
            if (pousser(&s)) { perdu(); skip = perte; }
        }
    }
#else
    const int perte = 70;                                     /* ~0,7 s d'envoi à 104 Hz */
    for (int ev = 0; ev < 300; ev++) {
        int repos = 5 + flux_rand(120);
        int dur = 20 + flux_rand(150);
        float amp = 100.0f + (float)flux_rand(900), tilt = (float)(flux_rand(60) - 30) / 57.3f;
        int axe = flux_rand(3);
        for (int k = 0; k < repos + dur; k++) {
            float t = (float)(k - repos), w = 0.0f;
            if (t >= 0.0f && t < (float)dur) w = sinf(3.14159f * t / (float)dur);
            float g = amp * w * sinf(t / 6.0f);
            s.ax = (int32_t)(1000.0f * sinf(tilt) + 800.0f * w * cosf(t / 5.0f)) + flux_rand(21) - 10;
            s.ay = (int32_t)(400.0f * w * sinf(t / 4.0f)) + flux_rand(21) - 10;
            s.az = (int32_t)(1000.0f * cosf(tilt) - 300.0f * w) + flux_rand(21) - 10;
            s.gx = (int32_t)(1000.0f * (axe == 0 ? g : g / 4.0f)) + flux_rand(4001) - 2000;
            s.gy = (int32_t)(1000.0f * (axe == 1 ? g : g / 5.0f)) + flux_rand(4001) - 2000;
            s.gz = (int32_t)(1000.0f * (axe == 2 ? g : g / 3.0f)) + flux_rand(4001) - 2000;
            if (skip > 0) { skip--; continue; }
            if (pousser(&s)) { perdu(); skip = perte; }
        }
    }
#endif
}
