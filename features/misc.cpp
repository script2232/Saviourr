#include "misc.h"

static bool g_lastStreamProof = false;

void Misc::Apply(Overlay& overlay, FeatureSettings& settings) {
    if (settings.streamProof != g_lastStreamProof) {
        overlay.SetStreamProof(settings.streamProof);
        g_lastStreamProof = settings.streamProof;
    }
}
