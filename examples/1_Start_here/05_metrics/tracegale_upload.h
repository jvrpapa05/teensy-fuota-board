// For your PC: what Sketch > Upload Using Programmer needs to send updates to Tracegale. Nothing of this goes into the board.
//
// It is a secret: do not put this file into Git, or send it around with a token in it.
// The upload reads this file by itself, so the sketch does not include it.

// The API token. It is in the Tracegale web app, under your name (at the foot of the sidebar) > Your account > New token:
// Read and write for Crashes and for Updates.
#define TRACEGALE_API_TOKEN ""  // "tg_..."

// Only if you have more than one project there: its short name, from the same page, under Your projects.
#define TRACEGALE_PROJECT ""

// Who gets the update with Tools > Programmer > Tracegale: upload and rollout. "" is for ALL boards, as in the web app.
// Or only the boards in a cohort, such as "test", which you set on a board's page there. Keep the line in any case.
#define TRACEGALE_ROLLOUT_COHORT ""
