// The enrollment token of your Tracegale project: paste it between the quotes.
// It is in the Tracegale web app, under Devices > Enrollment keys > New enrollment key.
//
// It is a secret: do not put this file into Git, or send it around with a token in it.
// The build reads this file by itself, so the sketch does not include it.
#define TRACEGALE_ENROLL_TOKEN ""  // "tge_..."

// Only for Sketch > Upload Using Programmer, which sends updates from here to Tracegale. This token is in the
// web app too: click your username, then API tokens. Use an account with the role Operator.
#define TRACEGALE_API_TOKEN ""  // "tg_..."
