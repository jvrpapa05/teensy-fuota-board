// For the BOARD: the enrollment token, with which it joins your Tracegale project. The build puts it into the firmware.
// Paste it between the quotes. It is in the Tracegale web app, under Devices > Enrollment keys > New key.
//
// It is a secret: do not put this file into Git, or send it around with a token in it.
// The build reads this file by itself, so the sketch does not include it.
#define TRACEGALE_ENROLL_TOKEN ""  // "tge_..."
