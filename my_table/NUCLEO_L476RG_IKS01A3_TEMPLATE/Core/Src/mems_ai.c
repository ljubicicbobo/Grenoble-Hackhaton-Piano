/**
 * mems_ai.c - Adaptateur NanoEdge AI (voir mems_ai.h)
 *
 * Deux générations d'API NanoEdge sont gérées :
 *  - API récente (celle de la baguette et de la table) : NEAI_INPUT_SIGNAL_LENGTH, init sans argument,
 *    ids 0..N-1, neai_get_class_name() ;
 *  - ancienne API : DATA_INPUT_USER/AXIS_NUMBER, knowledge.h, ids 1..N, id2class[].
 * Compilé seulement en mode NANOEDGE : la collecte n'a pas besoin de la librairie.
 */
#include "app_config.h"
#include "mems_ai.h"

#if APP_MODE == APP_MODE_NANOEDGE

#include <ctype.h>
#include <string.h>
#include "NanoEdgeAI.h"   /* généré par NanoEdge AI Studio */

#if defined(NEAI_INPUT_SIGNAL_LENGTH) && !defined(NEAI_NUMBER_OF_CLASSES)
#error "NanoEdgeAI.h ne vient pas d'une librairie de classification : refaire un projet N-Class classification dans le Studio"
#endif

#if defined(NEAI_INPUT_SIGNAL_LENGTH)            /* --- API récente --- */
#define AI_LEN        (NEAI_INPUT_SIGNAL_LENGTH * NEAI_INPUT_AXIS_NUMBER)
#define AI_CLASSES    NEAI_NUMBER_OF_CLASSES
#define AI_FIRST_ID   0
#define AI_ID_T       int
#define AI_INIT()     neai_classification_init()
#define AI_NAME(id)   neai_get_class_name(id)
#else                                            /* --- ancienne API --- */
#include "knowledge.h"
#define AI_LEN        (DATA_INPUT_USER * AXIS_NUMBER)
#define AI_CLASSES    CLASS_NUMBER
#define AI_FIRST_ID   1
#define AI_ID_T       NEAI_ID_TYPE
#define AI_INIT()     neai_classification_init(knowledge)
#define AI_NAME(id)   id2class[id]
#endif

#if AI_LEN != SIGNAL_LEN
#error "La librairie NanoEdge n'attend pas SIGNAL_LEN valeurs : verifier SIGNAL_SAMPLES et SIGNAL_AXES (Core/Inc/app_config.h) et le projet du Studio."
#endif

static float input[SIGNAL_LEN];
static float probs[AI_CLASSES];

int mems_ai_init(void)
{
    if (AI_INIT() != NEAI_OK) {
        return -1;
    }
    return (AI_CLASSES >= 2) ? AI_CLASSES : -2;
}

int mems_ai_classify(const uint16_t *signal)
{
    AI_ID_T id = 0;
    for (int i = 0; i < SIGNAL_LEN; i++) {
        input[i] = (float)signal[i];           /* NanoEdge travaille en float */
    }
    if (neai_classification(input, probs, &id) != NEAI_OK) {
        memset(probs, 0, sizeof(probs));
        return -1;
    }
    int k = (int)id - AI_FIRST_ID;
    return (k >= 0 && k < AI_CLASSES) ? k : -1;
}

int mems_ai_class_count(void)
{
    return AI_CLASSES;
}

const char *mems_ai_class_name(int k)
{
    return (k >= 0 && k < AI_CLASSES) ? AI_NAME(k + AI_FIRST_ID) : "?";
}

float mems_ai_class_prob(int k)
{
    return (k >= 0 && k < AI_CLASSES) ? probs[k] : 0.0f;
}

const float *mems_ai_probs(void)
{
    return probs;
}

int mems_ai_class_index(const char *name)
{
    for (int k = 0; k < AI_CLASSES; k++) {
        const char *a = AI_NAME(k + AI_FIRST_ID), *b = name;
        while (*a && *b && tolower((unsigned char)*a) == tolower((unsigned char)*b)) {
            a++;
            b++;
        }
        if (*a == '\0' && *b == '\0') {
            return k;
        }
    }
    return -1;
}

#else  /* mode COLLECTE : pas de librairie */

int mems_ai_init(void) { return -1; }
int mems_ai_classify(const uint16_t *signal) { (void)signal; return -1; }
int mems_ai_class_count(void) { return 0; }
const char *mems_ai_class_name(int k) { (void)k; return "?"; }
float mems_ai_class_prob(int k) { (void)k; return 0.0f; }
const float *mems_ai_probs(void) { static const float none[1] = {0.0f}; return none; }
int mems_ai_class_index(const char *name) { (void)name; return -1; }

#endif /* APP_MODE == APP_MODE_NANOEDGE */
