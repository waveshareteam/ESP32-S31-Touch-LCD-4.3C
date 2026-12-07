#pragma once

/** Play the optional speaker tone and start 48 kHz stereo capture. Returns microphone readiness. */
bool checkAudio(bool playTone);
/** Read one microphone block and update the dashboard meters. */
void pollMicrophones();
